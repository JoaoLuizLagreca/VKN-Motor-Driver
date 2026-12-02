/*
 * TODO: Detecção de erro das rodas e sensor de movimentação por encoder
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <driver.hpp>
#include <controller.hpp>
#include <servermacros.h>

void closure();
void treatData(uint8_t *data);

struct sockaddr_un addr;
int listen_sock, client;
uint8_t *buffer;
motor::driver motor_drv;
motor::controller ctrl(motor_drv);

int main() {
	int ret;
	int bfs = BUFFER_SIZE * sizeof(uint8_t);
	
	printf("Initializing motor driver server... \n");
	
	if (atexit(closure) != 0){
		perror("Error registering atexit");
		exit(EXIT_FAILURE);
	}
	
	unlink(SOCKET_NAME);
	
	listen_sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
	if (listen_sock == -1) {
		perror("Error creating server socket");
		exit(EXIT_FAILURE);
	}
	
	memset(&addr, 0, sizeof(struct sockaddr_un));
	addr.sun_family = AF_UNIX;
	strcpy(addr.sun_path, SOCKET_NAME);
	ret = bind(listen_sock, (const struct sockaddr *) &addr, 
		sizeof(struct sockaddr_un));
	if (ret == -1) {
		perror("Error binding socket");
		exit(EXIT_FAILURE);
	}
	
	ret = chmod(SOCKET_NAME, 
		S_IRUSR|S_IWUSR|
		S_IRGRP|S_IWGRP|
		S_IROTH|S_IWOTH
	);
	if (ret == -1) {
		perror("Error chmoding socket");
		exit(EXIT_FAILURE);
	}
	
	ret = listen(listen_sock, 5);
	if (ret == -1) {
		perror("Error listening to socket");
		exit(EXIT_FAILURE);
	}
	
	/* FIXME: Detectar erro */
	motor_drv.init();
	ctrl.update();
	
	printf("Motor driver server started\n");
	
	while (true) {
			client = accept(listen_sock, NULL, NULL);
			if (client == -1) {
				perror("Error accepting data");
				continue;
			}
			
			buffer = (uint8_t*) malloc(bfs);
			while (true) {
				memset(buffer, 0, bfs);
				ret = recv(client, buffer, bfs, 0);
				if (ret == -1){
					perror("Error receiving data");
					break;
				}
				if (ret == 0){
					break;
				}
				
				treatData(buffer);
			}
			
			free(buffer);
			close(client);
	}
	
}

void closure() {
	printf("Closing...");
	close(listen_sock);
	unlink(SOCKET_NAME);
	
	/* FIXME: Verificar se o driver foi iniciado */
	ctrl.setMovementMode(MVT_MODE_IDLE);
	motor_drv.free();
	
	return;
}

void treatData(uint8_t *data){
	printf("Received command %#04x\n", data[0]);

	int ret;
	uint8_t *r_buf;
	uint8_t buf_s = 0;
	
	switch(data[0]){
		case FUNC_FORWARD:
			ctrl.setMovementMode(MVT_MODE_FWRD);
		break;

		case FUNC_BACKWARD:
			ctrl.setMovementMode(MVT_MODE_BACK);
		break;

		case FUNC_STOP:
			ctrl.setMovementMode(MVT_MODE_STOP);
		break;

		case FUNC_IDLE:
			ctrl.setMovementMode(MVT_MODE_IDLE);
		break;

		case FUNC_CLKWISE:
			ctrl.setMovementMode(MVT_MODE_CLKW);
		break;

		case FUNC_CCKWISE:
			ctrl.setMovementMode(MVT_MODE_CCKW);
		break;

		case FUNC_SETSPEED:
			ctrl.setSpeed(data[1]);
		break;

		case FUNC_GETSPEED:
			buf_s = sizeof(uint8_t);
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = ctrl.getSpeed();

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETSPEED Error responding client");
			}
		break;

		case FUNC_SETANGLE:
			ctrl.setAngle(data[1]);
		break;

		case FUNC_GETANGLE:
			buf_s = sizeof(int8_t);
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = ctrl.getAngle();

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETANGLE Error responding client");
			}
		break;

		case FUNC_CHKSPEED:
			buf_s = sizeof(uint8_t) * 2;
			r_buf = (uint8_t *)malloc(buf_s);
			/* FIXME: CHKSPEED deve retornar a velocidade REAL identificada pelos sensores, e não o alvo */
			r_buf[0] = motor_drv.getWheelSpeed(MOTOR_A);
			r_buf[1] = motor_drv.getWheelSpeed(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("CHKSPEED Error responding client");
			}
		break;

		case FUNC_GETWSPED:
			buf_s = sizeof(uint8_t) * 2;
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = motor_drv.getWheelSpeed(MOTOR_A);
			r_buf[1] = motor_drv.getWheelSpeed(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETWSPED Error responding client");
			}
		break;

		case FUNC_SLWSPEED:
			motor_drv.setWheelSpeed(MOTOR_A, data[1]);
		break;

		case FUNC_SRWSPEED:
			motor_drv.setWheelSpeed(MOTOR_B, data[1]);
		break;

		case FUNC_GETWMODE:
			buf_s = sizeof(uint8_t) * 2;
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = motor_drv.getWheelMode(MOTOR_A);
			r_buf[1] = motor_drv.getWheelMode(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETWMODE Error responding client");
			}
		break;
	}
}
