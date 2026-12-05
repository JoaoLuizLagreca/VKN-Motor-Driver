#pragma once

#include "libmotor.h"
#include "servermacros.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "driver.hpp"

/* Driver functions */
int motor_get_driver_socket() {
    struct sockaddr_un addr;

    int sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    if(sock == -1) {
        perror("Error creating client socket");
    }

    memset(&addr, 0, sizeof(struct sockaddr_un));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_NAME);

    int ret = connect(sock, (const struct sockaddr *) &addr,
                  sizeof(struct sockaddr_un));
    if (ret == -1) {
        perror("Error connecting to server socket");
        close(sock);
        return -1;
    }

    return sock;
}

void motor_close_driver_socket(int *socket) {
    close(*socket);
}

/* Basic commands */
void motor_set_movement_mode(int *socket, uint8_t mode) {
    uint8_t *buffer;
    buffer = (uint8_t*) malloc(sizeof(uint8_t));

    switch (mode) {
        case MOTOR_MOVEMENT_MODE_IDLE:
            buffer[0] = FUNC_IDLE;
        break;
        case MOTOR_MOVEMENT_MODE_STOP:
            buffer[0] = FUNC_STOP;
        break;
        case MOTOR_MOVEMENT_MODE_FORWARD:
            buffer[0] = FUNC_FORWARD;
        break;
        case MOTOR_MOVEMENT_MODE_BACKWARD:
            buffer[0] = FUNC_BACKWARD;
        break;
        case MOTOR_MOVEMENT_MODE_CLKWISE:
            buffer[0] = FUNC_CLKWISE;
        break;
        case MOTOR_MOVEMENT_MODE_CCKWISE:
            buffer[0] = FUNC_CCKWISE;
        break;
        default:
            perror("Invalid movement mode");
            free(buffer);
        return;
    }

    send(*socket, buffer, sizeof(uint8_t), MSG_EOR);
    free(buffer);
}

uint8_t motor_get_movement_mode(int *socket) {

    uint8_t ret;
    struct motors_mode *mm = malloc(sizeof(struct motors_mode));

    motor_get_motors_mode(socket, mm);
    switch(mm->motor_a | (mm->motor_b << 8)) {
        case WHEEL_MODE_FORW | (WHEEL_MODE_FORW << 8):
            ret = MOTOR_MOVEMENT_MODE_FORWARD;
        break;
        case WHEEL_MODE_BACK | (WHEEL_MODE_BACK << 8):
            ret = MOTOR_MOVEMENT_MODE_BACKWARD;
        break;
        case WHEEL_MODE_FORW | (WHEEL_MODE_BACK << 8):
            ret = MOTOR_MOVEMENT_MODE_CLKWISE;
        break;
        case WHEEL_MODE_BACK | (WHEEL_MODE_FORW << 8):
            ret = MOTOR_MOVEMENT_MODE_CCKWISE;
        break;
        case WHEEL_MODE_IDLE | (WHEEL_MODE_IDLE << 8):
            ret = MOTOR_MOVEMENT_MODE_IDLE;
        break;
        case WHEEL_MODE_STOP | (WHEEL_MODE_STOP << 8):
            ret = MOTOR_MOVEMENT_MODE_STOP;
        break;
        default:
            ret = MOTOR_MOVEMENT_MODE_CUSTOM;
        break;
    }

    free(mm);
    return ret;
}

void motor_set_speed(int *socket, uint8_t speed) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t) * 2;
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_SETSPEED;
    buffer[1] = speed;

    send(*socket, buffer, bfs, MSG_EOR);
    free(buffer);
}

uint8_t motor_get_speed(int *socket) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t);
    int bfr = sizeof(uint8_t);
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_GETSPEED;

    send(*socket, buffer, bfs, MSG_EOR);

    free(buffer);
    buffer = (uint8_t*) malloc(bfr);

    recv(*socket, buffer, bfr, 0);

    uint8_t ret  = buffer[0];
    free(buffer);

    return ret;
}

void motor_set_angle(int *socket, int8_t angle) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t) * 2;
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_SETANGLE;
    buffer[1] = angle;

    send(*socket, buffer, bfs, MSG_EOR);
    free(buffer);
}

int8_t motor_get_angle(int *socket) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t);
    int bfr = sizeof(int8_t);
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_GETANGLE;

    send(*socket, buffer, bfs, MSG_EOR);

    free(buffer);
    buffer = (uint8_t*) malloc(bfr);

    recv(*socket, buffer, bfr, 0);

    int8_t ret  = (int8_t)buffer[0];
    free(buffer);

    return ret;
}

/* Advanced commands */
void motor_check_motors_speed(int *socket, struct motors_speed *ms) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t);
    int bfr = sizeof(struct motors_speed);
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_CHKSPEED;

    send(*socket, buffer, bfs, MSG_EOR);

    free(buffer);
    buffer = (uint8_t*) malloc(bfr);

    recv(*socket, buffer, bfr, 0);

    ms->motor_a = buffer[0];
    ms->motor_b = buffer[1];

    free(buffer);
}

void motor_get_targeted_motors_speed(int *socket, struct motors_speed *ms) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t);
    int bfr = sizeof(struct motors_speed);
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_GETWSPED;

    send(*socket, buffer, bfs, MSG_EOR);

    free(buffer);
    buffer = (uint8_t*) malloc(bfr);

    recv(*socket, buffer, bfr, 0);

    ms->motor_a = buffer[0];
    ms->motor_b = buffer[1];

    free(buffer);
}

void motor_set_motor_a_speed(int *socket, uint8_t speed) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t) * 2;
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_SLWSPEED;
    buffer[1] = speed;

    send(*socket, buffer, bfs, MSG_EOR);
    free(buffer);
}

void motor_set_motor_b_speed(int *socket, uint8_t speed) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t) * 2;
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_SRWSPEED;
    buffer[1] = speed;

    send(*socket, buffer, bfs, MSG_EOR);
    free(buffer);
}

void motor_get_motors_mode(int *socket, struct motors_mode *mm) {
    uint8_t *buffer;
    int bfs = sizeof(uint8_t);
    int bfr = sizeof(struct motors_mode);
    buffer = (uint8_t*) malloc(bfs);

    buffer[0] = FUNC_GETWMODE;

    send(*socket, buffer, bfs, MSG_EOR);

    free(buffer);
    buffer = (uint8_t*) malloc(bfr);

    recv(*socket, buffer, bfr, 0);

    mm->motor_a = buffer[0];
    mm->motor_b = buffer[1];

    free(buffer);
}

void motor_set_motor_a_mode(int *socket, uint8_t mode) {
    /* TODO: Implementar primeiro no servidor */
    perror("This function is a stub");
}

void motor_set_motor_b_mode(int *socket, uint8_t mode) {
    /* TODO: Implementar primeiro no servidor */
    perror("This function is a stub");
}
