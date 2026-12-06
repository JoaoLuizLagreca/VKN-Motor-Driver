#include <stdint.h>

#define MOTOR_MOVEMENT_MODE_IDLE         0x00 /* Set to idle */
#define MOTOR_MOVEMENT_MODE_STOP         0x01 /* Break */
#define MOTOR_MOVEMENT_MODE_FORWARD      0x02 /* Move forward */
#define MOTOR_MOVEMENT_MODE_BACKWARD     0x03 /* Move backwad */
#define MOTOR_MOVEMENT_MODE_CLKWISE      0x04 /* Turn clockwise */
#define MOTOR_MOVEMENT_MODE_CCKWISE      0x05 /* Turn counter-clockwise */
#define MOTOR_MOVEMENT_MODE_CUSTOM       0x06 /* Motors mode have been individually changed, read-only */

#ifdef __cplusplus
extern "C" {
#endif

struct motors_speed {
    uint8_t motor_a;
    uint8_t motor_b;
};

struct motors_mode {
    uint8_t motor_a;
    uint8_t motor_b;
};


/* Driver functions */
int     motor_get_driver_socket();
void     motor_close_driver_socket(int *socket);

/* Basic commands */
void    motor_set_movement_mode(int *socket, uint8_t mode);
uint8_t motor_get_movement_mode(int *socket);
void    motor_set_speed(int *socket, uint8_t speed);
uint8_t motor_get_speed(int *socket);
void    motor_set_angle(int *socket, int8_t angle);
int8_t  motor_get_angle(int *socket);

/* Advanced commands */
void    motor_check_motors_speed(int *socket, struct motors_speed *ms);
void    motor_get_targeted_motors_speed(int *socket, struct motors_speed *ms);
void    motor_set_motor_a_speed(int *socket, uint8_t speed);
void    motor_set_motor_b_speed(int *socket, uint8_t speed);
void    motor_get_motors_mode(int *socket, struct motors_mode *mm);
void    motor_set_motor_a_mode(int *socket, uint8_t mode);
void    motor_set_motor_b_mode(int *socket, uint8_t mode);

#ifdef __cplusplus
}
#endif
