#pragma once

#include <pwm.hpp>
#include <stdio.h>
#include <stdint.h>
#include <thread>
#include <sched.h>
#include <gpiod.h>
#include <string.h>
#include <unistd.h>
#include <memory>

using namespace std;

const struct sched_param sp = {
    .sched_priority = 80
};

namespace motor {
    pwm_motor::pwm_motor(struct gpiod_line *ln, char *line_name) {
        this->ln = ln;

        int ret = gpiod_line_request_output(ln, line_name, 1);
        if (ret != 0) {
            perror("Output request error");
            fprintf(stderr, "%s: %s", line_name, strerror(errno));
            return;
        }

        speed = 0xFF;
    }

    void pwm_motor::free() {
        gpiod_line_release(ln);
    }

    void pwm_motor::setSpeed(uint8_t speed) {
        this->speed = speed;
    }

    uint8_t pwm_motor::getSpeed() {
        return speed;
    }

    struct gpiod_line *pwm_motor::getLine() {
        return ln;
    }

    pwm::pwm(
        motor::pwm_motor &pwm_a,
        motor::pwm_motor &pwm_b
    ) : pwmd_a(pwm_a), pwmd_b(pwm_b) {
        return;
    }

    void pwm::run() {

        sched_setscheduler(0, SCHED_FIFO, &sp);

        useconds_t us_total = 1000000 / PWM_FREQ;
        useconds_t dtc_time_1, dtc_time_2;
        uint8_t speed_a, speed_b, speed_1, speed_2;
        struct gpiod_line *ln_a = pwmd_a.getLine(),
                          *ln_b = pwmd_b.getLine(),
                          *ln_1, *ln_2;
        bool init_pulse;

        while (running) {
            speed_a = pwmd_a.getSpeed();
            speed_b = pwmd_b.getSpeed();
            if (speed_a >= speed_b) {
                speed_1 = speed_b >= PWM_MIN_DUTY ? speed_b : 0x00;
                speed_2 = speed_a <= PWM_MAX_DUTY ? speed_a : 0xFF;
                ln_1 = ln_b;
                ln_2 = ln_a;
            } else {
                speed_1 = speed_a >= PWM_MIN_DUTY ? speed_a : 0x00;
                speed_2 = speed_b <= PWM_MAX_DUTY ? speed_b : 0xFF;
                ln_1 = ln_a;
                ln_2 = ln_b;
            }

            init_pulse = speed_2 > PWM_MIN_DUTY ? 1 : 0;
            gpiod_line_set_value(ln_2, init_pulse);
            gpiod_line_set_value(ln_1, init_pulse);
            if (init_pulse == 0 || speed_1 >= PWM_MAX_DUTY) {
               usleep(us_total);
            } else {
                dtc_time_1 = (us_total * speed_1) / 0xFF;
                dtc_time_2 = ((us_total * speed_2) / 0xFF) - dtc_time_1;
                usleep(dtc_time_1);
                gpiod_line_set_value(ln_1, 0);
                usleep(dtc_time_2);
                gpiod_line_set_value(ln_2, 0);
                usleep(us_total - dtc_time_2 - dtc_time_1);
            }
        }
    }

    void pwm::start() {
        running = true;
        thr = std::unique_ptr<std::thread>(new std::thread(&pwm::run, this));
        thr->detach();
    }

    void pwm::kill() {
        running = false;
        thr->join();
        pwmd_a.free();
        pwmd_b.free();
    }

}
