#include "Palle.h"

#include <array>
#include <chrono>
#include <cstring>
#include <errno.h>
#include <iostream>
#include <thread>

#include <gpiod.h>

namespace {
constexpr int sequenceForward[8][4] = {
    {1, 0, 0, 0}, {1, 1, 0, 0}, {0, 1, 0, 0}, {0, 1, 1, 0},
    {0, 0, 1, 0}, {0, 0, 1, 1}, {0, 0, 0, 1}, {1, 0, 0, 1}
};

constexpr int sequenceReverse[8][4] = {
    {1, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 1, 1}, {0, 0, 1, 0},
    {0, 1, 1, 0}, {0, 1, 0, 0}, {1, 1, 0, 0}, {1, 0, 0, 0}
};
}

Palle::Palle()
{
    stopRequested_.store(false);
    coils_ = {17, 18, 27, 22};
    chip_ = nullptr;
    request_ = nullptr;
}

Palle::~Palle()
{
    shutdown();
}

bool Palle::initialize()
{
    chip_ = gpiod_chip_open("/dev/gpiochip0");
    if (chip_ == nullptr) {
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
                  lineConfig, coils_.data(), coils_.size(), lineSettings) < 0) {
        std::cerr << "Failed to add line settings: " << std::strerror(errno) << '\n';
        ok = false;
    }

    if (ok) {
        gpiod_request_config_set_consumer(requestConfig, "PalleStepper");
        request_ = gpiod_chip_request_lines(chip_, requestConfig, lineConfig);
        if (request_ == nullptr) {
            std::cerr << "Failed to request GPIO lines: " << std::strerror(errno) << '\n';
            ok = false;
        }
    }

    gpiod_line_settings_free(lineSettings);
    gpiod_line_config_free(lineConfig);
    gpiod_request_config_free(requestConfig);

    if (!ok) {
        shutdown();
    }

    return ok;
}

void Palle::requestStop()
{
    stopRequested_.store(true);
}

bool Palle::setCoils(const int values[4])
{
    if (request_ == nullptr) {
        std::cerr << "GPIO request is not initialized\n";
        return false;
    }

    std::array<gpiod_line_value, 4> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = values[i] ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;
    }

    if (gpiod_line_request_set_values(request_, out.data()) < 0) {
        std::cerr << "Failed to set GPIO values: " << std::strerror(errno) << '\n';
        return false;
    }

    return true;
}

void Palle::allCoilsOff()
{
    static constexpr int off[4] = {0, 0, 0, 0};
    if (!setCoils(off)) {
        stopRequested_.store(true);
    }
}

bool Palle::rotate(int timeMs, const int sequence[8][4], const char* direction, int stepDelayMs)
{
    auto startTime = std::chrono::steady_clock::now();
    int step = 0;

    std::cout << "Motor rotating " << direction << " for " << timeMs << "ms\n";
    while (!stopRequested_.load()) {
        const auto now = std::chrono::steady_clock::now();
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();
        if (elapsed >= timeMs) {
            break;
        }

        if (!setCoils(sequence[step])) {
            stopRequested_.store(true);
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(stepDelayMs));
        step = (step + 1) & 7;
    }

    allCoilsOff();
    std::cout << "Motor stopped - all coils OFF\n";
    return !stopRequested_.load();
}

bool Palle::rotateForward(int timeMs, int stepDelayMs)
{
    return rotate(timeMs, sequenceForward, "FORWARD", stepDelayMs);
}

bool Palle::rotateReverse(int timeMs, int stepDelayMs)
{
    return rotate(timeMs, sequenceReverse, "REVERSE", stepDelayMs);
}

void Palle::shutdown()
{
    allCoilsOff();

    if (request_ != nullptr) {
        gpiod_line_request_release(request_);
        request_ = nullptr;
    }

    if (chip_ != nullptr) {
        gpiod_chip_close(chip_);
        chip_ = nullptr;
    }
}
