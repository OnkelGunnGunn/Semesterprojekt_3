// Stepper Motor Control on Raspberry Pi with libgpiod v2 (BCM numbering)

#include <array>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <errno.h>
#include <iostream>
#include <string>
#include <thread>

#include <gpiod.h>

namespace {
std::atomic<bool> stopRequested{false};

constexpr std::array<unsigned int, 4> coils = {17, 18, 27, 22};  // BCM pins
constexpr int runtime = 40000;   // milliseconds
constexpr int stepDelay = 1;    // milliseconds
constexpr int diagnosticStepDelay = 15;  // milliseconds

constexpr int sequenceForward[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
    {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
};

constexpr int sequenceReverse[8][4] = {
    {1, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 1, 1}, {0, 0, 1, 0},
    {0, 1, 1, 0}, {0, 1, 0, 0}, {1, 1, 0, 0}, {1, 0, 0, 0}
};

struct GpioContext {
    gpiod_chip* chip = nullptr;
    gpiod_line_request* request = nullptr;
};

void onSignal(int) {
    stopRequested.store(true);
}

void cleanupGpio(GpioContext& ctx) {
    if (ctx.request != nullptr) {
        gpiod_line_request_release(ctx.request);
        ctx.request = nullptr;
    }
    if (ctx.chip != nullptr) {
        gpiod_chip_close(ctx.chip);
        ctx.chip = nullptr;
    }
}

bool initializeGpio(GpioContext& ctx) {
    ctx.chip = gpiod_chip_open("/dev/gpiochip0");
    if (ctx.chip == nullptr) {
        std::cerr << "Failed to open /dev/gpiochip0: " << std::strerror(errno) << '\n';
        return false;
    }

    gpiod_line_settings* lineSettings = gpiod_line_settings_new();
    gpiod_line_config* lineConfig = gpiod_line_config_new();
    gpiod_request_config* requestConfig = gpiod_request_config_new();
    if (lineSettings == nullptr || lineConfig == nullptr || requestConfig == nullptr) {
        std::cerr << "Failed to allocate gpiod configuration objects\n";
        gpiod_line_settings_free(lineSettings);
        gpiod_line_config_free(lineConfig);
        gpiod_request_config_free(requestConfig);
        return false;
    }

    bool ok = true;
    if (gpiod_line_settings_set_direction(lineSettings, GPIOD_LINE_DIRECTION_OUTPUT) < 0) {
        std::cerr << "Failed to set line direction: " << std::strerror(errno) << '\n';
        ok = false;
    }

    if (ok && gpiod_line_config_add_line_settings(
                  lineConfig, coils.data(), coils.size(), lineSettings) < 0) {
        std::cerr << "Failed to add line settings: " << std::strerror(errno) << '\n';
        ok = false;
    }

    if (ok) {
        gpiod_request_config_set_consumer(requestConfig, "PalleStepper");
        ctx.request = gpiod_chip_request_lines(ctx.chip, requestConfig, lineConfig);
        if (ctx.request == nullptr) {
            std::cerr << "Failed to request GPIO lines: " << std::strerror(errno) << '\n';
            ok = false;
        }
    }

    gpiod_line_settings_free(lineSettings);
    gpiod_line_config_free(lineConfig);
    gpiod_request_config_free(requestConfig);
    return ok;
}

bool setCoils(const GpioContext& ctx, const int values[4]) {
    std::array<gpiod_line_value, 4> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = values[i] ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;
    }
    if (gpiod_line_request_set_values(ctx.request, out.data()) < 0) {
        std::cerr << "Failed to set GPIO values: " << std::strerror(errno) << '\n';
        return false;
    }
    return true;
}

void allCoilsOff(const GpioContext& ctx) {
    static constexpr int off[4] = {0, 0, 0, 0};
    if (!setCoils(ctx, off)) {
        stopRequested.store(true);
    }
}

void rotateMotor(
    const GpioContext& ctx,
    int timeMs,
    const int sequence[8][4],
    const char* direction,
    int stepDelayMs) {
    auto startTime = std::chrono::steady_clock::now();
    int step = 0;

    std::cout << "Motor rotating " << direction << " for " << timeMs << "ms\n";
    while (!stopRequested.load()) {
        const auto now = std::chrono::steady_clock::now();
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();
        if (elapsed >= timeMs) {
            break;
        }

        if (!setCoils(ctx, sequence[step])) {
            stopRequested.store(true);
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(stepDelayMs));
        step = (step + 1) & 7;
    }

    allCoilsOff(ctx);
    std::cout << "Motor stopped - all coils OFF\n";
}
}  // namespace