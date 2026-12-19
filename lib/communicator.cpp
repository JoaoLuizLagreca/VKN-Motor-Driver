#define ARRAY_SIZE(_array) \
    (sizeof(_array) / sizeof(*(_array)))

#include "communicator.hpp"
#include "drivermacros.h"
#include <cstdio>
#include <string>

namespace motor {
    communicator::communicator() {
        return;
    }

    int communicator::setup() {
        char * api_path;
        for(int i=0; i<ARRAY_SIZE(motors); i++) {
            api_path = std::strcat(std::strcat((char *)(driver_path), motor_names[i]), "/");
            motors[i].mode = std::fopen(strcat(api_path, "mode"), "a+");
            motors[i].speed = std::fopen(strcat(api_path, "speed"), "a+");
            if(!(motors[i].mode && motors[i].speed)) {
                perror("Error opening motor descriptors");
                free();
                return -1;
            }
        }

        return 0;
    }

    void communicator::free() {
        for(int i=0; i<ARRAY_SIZE(motors); i++) {
            if (motors[i].speed) {
                std::fclose(motors[i].speed);
            }
            if (motors[i].mode) {
                std::fclose(motors[i].mode);
            }
        }
    }

    void communicator::setWheelSpeed(uint8_t wheel, uint8_t speed) {
        if (wheel < 0 || wheel >= 1) {
            perror("Invalid wheel ID");
            return;
        }

        std::fprintf(motors[wheel].speed, "%u", speed);
    }

    uint8_t communicator::getWheelSpeed(uint8_t wheel) {
        int n;
        uint8_t r_speed;
        char *buf = (char *)malloc(sizeof(char)*4);

        n = std::fread(buf, sizeof(char), 3, motors[wheel].speed);
        buf[n] = '\0';

        r_speed = static_cast<uint8_t>(std::stoi(std::string(buf)));

        std::free(buf);

        return r_speed;
    }

    void communicator::setWheelMode(uint8_t wheel, uint8_t mode) {
        if (wheel < 0 || wheel >= 1) {
            perror("Invalid wheel ID");
            return;
        }

        switch (mode) {
            case WHEEL_MODE_IDLE ||
                 WHEEL_MODE_STOP ||
                 WHEEL_MODE_FORW ||
                 WHEEL_MODE_BACK:
                std::fprintf(motors[wheel].mode, "%u", mode);
            break;
            default:
                perror("Invalid mode ID");
            return;
        }
    }

    uint8_t communicator::getWheelMode(uint8_t wheel) {
        int n;
        uint8_t r_mode;
        char *buf = (char *)malloc(sizeof(char)*2);

        n = std::fread(buf, sizeof(char), 1, motors[wheel].mode);
        buf[n] = '\0';

        r_mode = static_cast<uint8_t>(std::stoi(std::string(buf)));

        std::free(buf);

        return r_mode;
    }
}
