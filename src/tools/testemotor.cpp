#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include "servermacros.h"
#include <bits/stdint-uintn.h>
#include <string.h>

struct sockaddr_un addr;
int talk_sock;


void sendCommand(uint8_t comm, uint8_t* args, int size){
	int ret;
	uint8_t *buffer;
	buffer = (uint8_t*) malloc(sizeof(uint8_t) + size);
	buffer[0] = comm;
	memcpy(&buffer[1], args, size);
	
	send(talk_sock, buffer, sizeof(uint8_t) + size, MSG_EOR);
	
	free(buffer);
}

void moveDirection() {
	uint8_t *args = (uint8_t*)malloc(sizeof(uint8_t));
	for (int8_t angle = -90; angle <= 90; angle++) {
		args[0] = angle;
		//args[0] = 0;
		sendCommand(FUNC_SETANGLE, args, 1);
		usleep(20000);
	}

	free(args);
}

void testAngle(int angle) {
	uint8_t *args =  (uint8_t*)malloc(sizeof(uint8_t));
	args[0] = (int8_t)angle;

	printf("- %dº\n", angle);
	sendCommand(FUNC_SETANGLE, args, 1);
	sleep(2);

	free(args);
}

int main(){
	int ret;
	
	talk_sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
	if(talk_sock == -1) {
		perror("Error creating client socket");
		exit(EXIT_FAILURE);
	}
	
	memset(&addr, 0, sizeof(struct sockaddr_un));
	addr.sun_family = AF_UNIX;
	strcpy(addr.sun_path, SOCKET_NAME);
	
	ret = connect(talk_sock, (const struct sockaddr *) &addr,
		sizeof(struct sockaddr_un));
	if (ret == -1) {
		perror("Error connecting to server socket");
		exit(EXIT_FAILURE);
	}

	uint8_t speed[]={0xFF};
	uint8_t init_angle[]={(int8_t)(0)};
	sendCommand(FUNC_SETSPEED, speed, 1);
	
	printf("Frente\n");
	sendCommand(FUNC_FORWARD, NULL, 0);
	testAngle(-90);
	testAngle(-45);
	testAngle(-20);
	testAngle(0);
	testAngle(20);
	testAngle(45);
	testAngle(90);
	/*
	sendCommand(FUNC_SETANGLE, init_angle, 1);
	sleep(1);
	moveDirection();
	*/
	printf("Trás\n");
	sendCommand(FUNC_BACKWARD, NULL, 0);
	testAngle(-90);
	testAngle(-45);
	testAngle(-20);
	testAngle(0);
	testAngle(20);
	testAngle(45);
	testAngle(90);
	/*
	sendCommand(FUNC_SETANGLE, init_angle, 1);
	sleep(1);
	moveDirection();
	*/
	printf("Freio\n");
	sendCommand(FUNC_STOP, NULL, 0);
	sleep(3);
	printf("Descanso\n");
	sendCommand(FUNC_IDLE, NULL, 0);
	
	close(talk_sock);
	return 0;
}
