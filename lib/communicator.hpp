#pragma once
#include <stdint.h>
#include "servermacros.h"
#include <cstring>
#include <cstdio>

namespace motor {
    class communicator {
        private:
            struct motor_api {
                FILE *speed, *mode;
            } motors[2];
            const char *motor_names[2] = {
              "motor_a",
              "motor_b"
            };
            const char *driver_path = DEV_PATH "/";

        public:
            communicator();
            int    setup();
            void    free();
            void    setWheelSpeed(uint8_t wheel, uint8_t speed);
            uint8_t getWheelSpeed(uint8_t wheel);
            void    setWheelMode(uint8_t wheel, uint8_t mode);
            uint8_t getWheelMode(uint8_t wheel);
    };
}
