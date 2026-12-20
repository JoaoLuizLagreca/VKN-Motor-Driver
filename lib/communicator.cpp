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
        char * api_path, *sp_path, *md_path;
        int
        len_p = sizeof(char)*(strlen(driver_path)+9),
        len_s = len_p + sizeof(char)*7,
        len_m = len_p + sizeof(char)*5;
        for(int i=0; i<ARRAY_SIZE(motors); i++) {
            api_path = (char *)std::malloc(len_p);
            sp_path = (char *)std::malloc(len_s);
            md_path = (char *)std::malloc(len_m);
            std::strcpy(api_path, driver_path);
            std::strcat(api_path, motor_names[i]);
            std::strcat(api_path, "/");
            std::strcpy(sp_path, api_path);
            std::strcpy(md_path, api_path);
            std::strcat(sp_path, "speed");
            std::strcat(md_path, "mode");
            motors[i].mode = std::fopen(md_path, "a+");
            motors[i].speed = std::fopen(sp_path, "a+");
            std::setvbuf(motors[i].speed, NULL, _IONBF, 0);
            std::setvbuf(motors[i].mode,  NULL, _IONBF, 0);
            if(!(motors[i].mode && motors[i].speed)) {
                perror("Error opening motor descriptors");
                free();
                std::free(api_path);
                std::free(sp_path);
                std::free(md_path);
                return -1;
            }
            std::free(api_path);
            std::free(sp_path);
            std::free(md_path);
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
        if (wheel < 0 || wheel > 1) {
            perror("Invalid wheel ID");
            return;
        }
        if(!motors[wheel].speed) {
            perror("File descriptor unavailable");
            return;
        }

        int ret = std::fprintf(motors[wheel].speed, "%u\n", speed);

        if (ret < 0) {
            perror("Error writing speed");
        }
    }

    uint8_t communicator::getWheelSpeed(uint8_t wheel) {
        if(!motors[wheel].speed) {
            perror("File descriptor unavailable");
            return 0;
        }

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
        if (wheel < 0 || wheel > 1) {
            perror("Invalid wheel ID");
            return;
        }
        if(!motors[wheel].mode) {
            perror("File descriptor unavailable");
            return;
        }

        int ret = std::fprintf(motors[wheel].mode, "%u\n", mode);

        if (ret < 0) {
            perror("Error writing mode");
        }
    }

    uint8_t communicator::getWheelMode(uint8_t wheel) {
        if(!motors[wheel].mode) {
            perror("File descriptor unavailable");
            return 0;
        }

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
