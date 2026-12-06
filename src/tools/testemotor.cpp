#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "libmotor.h"
#include "servermacros.h"

typedef char byte;

int talk_sock;

int main(){
	int ret;
	
	talk_sock = motor_get_driver_socket();
	
	motor_set_angle(&talk_sock, 0);
	motor_set_speed(&talk_sock, 0xFF);

	printf("Frente\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_FORWARD);
	sleep(3);
	printf("Trás\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_BACKWARD);
	sleep(3);
	printf("Freio\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_STOP);
	sleep(3);
	printf("Descanso\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_IDLE);
	
	motor_close_driver_socket(&talk_sock);
	return 0;
}
