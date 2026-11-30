#pragma once

#define PWM_FREQ 15000
#define PWM_MAX_DUTY 255
#define PWM_MIN_DUTY 0

#include <stdint.h>
#include <gpiod.h>
#include <thread>
#include <memory>

using namespace std;

namespace motor {
    class pwm {
    private:
        struct gpiod_line *ln;
        uint8_t speed;
        std::unique_ptr<std::thread> thr;
        void run();
        bool running;
    public:
        pwm(struct gpiod_line *ln, char *line_name);
        void start();
        void kill();
        void setSpeed(uint8_t speed);
        uint8_t getSpeed();
    };
}
