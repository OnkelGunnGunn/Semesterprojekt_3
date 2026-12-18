#ifndef PALLE_H
#define PALLE_H

#include <array>
#include <atomic>

struct gpiod_chip;
struct gpiod_line_request;

class Palle
{
public:
    Palle();
    ~Palle();

    Palle(const Palle&) = delete;
    Palle& operator=(const Palle&) = delete;

    bool initialize();
    void requestStop();
    bool rotateForward(int timeMs, int stepDelayMs);
    bool rotateReverse(int timeMs, int stepDelayMs);
    void allCoilsOff();
    void shutdown();

private:
    bool rotate(int timeMs, const int sequence[8][4], const char* direction, int stepDelayMs);
    bool setCoils(const int values[4]);

private:
    std::atomic<bool> stopRequested_;
    std::array<unsigned int, 4> coils_;
    gpiod_chip* chip_;
    gpiod_line_request* request_;
};

#endif
