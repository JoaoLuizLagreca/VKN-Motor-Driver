#pragma once

#define PWM_FREQ 15000
#define PWM_MAX_DUTY 255
#define PWM_MIN_DUTY 0

#include <stdint.h>
#include <gpiod.h>
#include <thread>
#include <memory.h>

using namespace std;

namespace motor {

    class pwm_motor {
    private:
        uint8_t speed;
        struct gpiod_line *ln;
    public:
        pwm_motor(struct gpiod_line *ln, char *line_name);
        void free();
        void setSpeed(uint8_t speed);
        uint8_t getSpeed();
        struct gpiod_line *getLine();
    };

    class pwm {
    private:
        pwm_motor &pwmd_a, &pwmd_b;
        std::unique_ptr<std::thread> thr;
        void run();
        bool running;
    public:
        explicit pwm(
            motor::pwm_motor &pwm_a,
            motor::pwm_motor &pwm_b
        );
        void start();
        void kill();
    };
}
