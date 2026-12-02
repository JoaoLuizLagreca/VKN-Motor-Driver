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
    pwm::pwm(struct gpiod_line *ln, char *line_name) {
        this->ln = ln;
        speed = 0xFF;

        int ret = gpiod_line_request_output(ln, line_name, 1);
        if (ret != 0) {
            perror("Output request error");
            fprintf(stderr, "%s: %s", line_name, strerror(errno));
            return;
        }
    }

    void pwm::run() {

        sched_setscheduler(0, SCHED_FIFO, &sp);

        useconds_t us_total = 1000000 / PWM_FREQ;
        useconds_t dtc_time;

        while (running) {
            if (speed >= PWM_MAX_DUTY) {
                gpiod_line_set_value(ln, 1);
                usleep(us_total);
            } else if (speed <= PWM_MIN_DUTY) {
                gpiod_line_set_value(ln, 0);
                usleep(us_total);
            } else {
                dtc_time = (us_total * speed) / 0xFF; /* Evitar usar ponto-flutuante para gerar menos estresse na CPU - A FPU existe para acelerar, mas a quantidade de cálculos por segundo é mais limitada */

                gpiod_line_set_value(ln, 1);
                usleep(dtc_time);
                gpiod_line_set_value(ln, 0);
                usleep(us_total - dtc_time);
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
        gpiod_line_release(ln);
    }

    void pwm::setSpeed(uint8_t speed) {
        this->speed = speed;
    }

    uint8_t pwm::getSpeed() {
        return speed;
    }
}
