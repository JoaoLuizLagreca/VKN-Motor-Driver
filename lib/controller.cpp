#pragma once

#include "controller.hpp"
#include "communicator.hpp"
#include <stdio.h>
#include <stdlib.h>
#include "servermacros.h"
#include "drivermacros.h"
#include <cmath>
#include <numbers>
#include <math.h>


namespace motor {
    controller::controller(motor::communicator &comm) : comm(comm) {
        speed = 0xFF;
        angle = 0;
        mvt_mode = MVT_MODE_IDLE;
    }

    void controller::update_wheels(){
        float drift = cos(angle * M_PI / 180);
        uint8_t spa, spb;
        if(angle>0) {
            spb = speed * drift;
            spa = speed;
        } else {
            spa = speed * drift;
            spb = speed;
        }

        comm.setWheelSpeed(MOTOR_A, spa);
        comm.setWheelSpeed(MOTOR_B, spb);
    }

    void controller::update(){
        switch(mvt_mode){
            case MVT_MODE_IDLE:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_IDLE);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_IDLE);
            break;
            case MVT_MODE_STOP:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_STOP);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_STOP);
            break;
            case MVT_MODE_FWRD:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_FORW);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_FORW);
                update_wheels();
            break;
            case MVT_MODE_BACK:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_BACK);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_BACK);
                update_wheels();
            break;
            case MVT_MODE_CLKW:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_FORW);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_BACK);
                comm.setWheelSpeed(MOTOR_A, speed);
                comm.setWheelSpeed(MOTOR_B, speed);
            break;
            case MVT_MODE_CCKW:
                comm.setWheelMode(MOTOR_A, WHEEL_MODE_BACK);
                comm.setWheelMode(MOTOR_B, WHEEL_MODE_FORW);
                comm.setWheelSpeed(MOTOR_A, speed);
                comm.setWheelSpeed(MOTOR_B, speed);
            break;
        }
    }

    void controller::setMovementMode(uint8_t mvt_mode) {
        this->mvt_mode = mvt_mode; /* FIXME: Deve ser feito uma validação antes de aplicar o modo */
        update();
    }

    uint8_t controller::getMovementMode() {
        return mvt_mode;
    }

    void controller::setAngle(int8_t angle) {
        if (angle > 90 || angle < -90) {
            perror("Angle must be between -90° and 90°");
            return;
        }

        this->angle = angle;
        update();
    }

    int8_t controller::getAngle() {
        return angle;
    }

    void controller::setSpeed(uint8_t speed) {
        this->speed = speed;
        update();
    }

    uint8_t controller::getSpeed() {
        return this->speed;
    }
}
