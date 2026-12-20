#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "libmotor.h"
#include "servermacros.h"

typedef char byte;

int talk_sock;

void testSpeeds() {
	for (uint8_t i=0; i<0xFF; i++) {
		motor_set_speed(&talk_sock, i);
		usleep(20000);
	}
	sleep(1);
	for (uint8_t i=0xFF; i>0x00; i--) {
		motor_set_speed(&talk_sock, i);
		usleep(20000);
	}
}

void testAngles() {
	motor_set_speed(&talk_sock, 255);

	printf("-90º\n");
	motor_set_angle(&talk_sock, -90);
	sleep(2);
	printf("-30º\n");
	motor_set_angle(&talk_sock, -30);
	sleep(2);
	printf("-15º\n");
	motor_set_angle(&talk_sock, -15);
	sleep(2);
	printf("0º\n");
	motor_set_angle(&talk_sock, 0);
	sleep(2);
	printf("15º\n");
	motor_set_angle(&talk_sock, 15);
	sleep(2);
	printf("30º\n");
	motor_set_angle(&talk_sock, 30);
	sleep(2);
	printf("90º\n");
	motor_set_angle(&talk_sock, 90);
	sleep(2);
}

int main(){
	int ret;

	talk_sock = motor_get_driver_socket();

	motor_set_angle(&talk_sock, 0);
	motor_set_speed(&talk_sock, 0xFF);

	printf("Frente\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_FORWARD);
	testSpeeds();
	sleep(1);
	printf("Trás\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_BACKWARD);
	testSpeeds();
	sleep(1);
	printf("Freio\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_STOP);
	sleep(1);
	printf("Descanso\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_IDLE);
	sleep(1);

	printf("Testes de ângulo\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_FORWARD);
	testAngles();
	printf("Descanso\n");
	motor_set_movement_mode(&talk_sock, MOTOR_MOVEMENT_MODE_IDLE);


	motor_close_driver_socket(&talk_sock);
	return 0;
}
