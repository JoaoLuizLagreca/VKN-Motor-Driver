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
#include <controller.hpp>
#include <communicator.hpp>
#include <servermacros.h>
#include <drivermacros.h>

void closure();
void treatData(uint8_t *data);

struct sockaddr_un addr;
int listen_sock, client;
uint8_t *buffer;
motor::communicator comm;
motor::controller ctrl(comm);

void print_error(char *message);

int main() { /* FIXME: Isso não parece dar uma saída segura em caso de erros */
	int ret;
	struct stat info;
	int bfs = BUFFER_SIZE * sizeof(uint8_t);

	if (!(stat(DEV_PATH, &info) == 0 && S_ISDIR(info.st_mode))) {
		print_error("Kernel driver isn't loaded");
		exit(EXIT_FAILURE);
	}

	printf("Initializing motor driver server... \n");
	
	if (atexit(closure) != 0){
		print_error("Error registering atexit");
		exit(EXIT_FAILURE);
	}

	unlink(SOCKET_NAME);
	
	listen_sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
	if (listen_sock == -1) {
		print_error("Error creating server socket");
		exit(EXIT_FAILURE);
	}
	
	memset(&addr, 0, sizeof(struct sockaddr_un));
	addr.sun_family = AF_UNIX;
	strcpy(addr.sun_path, SOCKET_NAME);
	ret = bind(listen_sock, (const struct sockaddr *) &addr, 
		sizeof(struct sockaddr_un));
	if (ret == -1) {
		print_error("Error binding socket");
		exit(EXIT_FAILURE);
	}
	
	ret = chmod(SOCKET_NAME, 
		S_IRUSR|S_IWUSR|
		S_IRGRP|S_IWGRP|
		S_IROTH|S_IWOTH
	);
	if (ret == -1) {
		print_error("Error chmoding socket");
		exit(EXIT_FAILURE);
	}

	ret = comm.setup();
	if (ret < 0) {
		print_error("Error preparing kernel communicator");
		exit(EXIT_FAILURE);
	}
	
	ret = listen(listen_sock, 5);
	if (ret == -1) {
		print_error("Error listening to socket");
		exit(EXIT_FAILURE);
	}
	
	ctrl.update();
	
	printf("Motor driver server started\n");
	
	while (true) {
			client = accept(listen_sock, NULL, NULL);
			if (client == -1) {
				print_error("Error accepting data");
				continue;
			}
			
			buffer = (uint8_t*) malloc(bfs);
			while (true) {
				memset(buffer, 0, bfs);
				ret = recv(client, buffer, bfs, 0);
				if (ret == -1){
					print_error("Error receiving data");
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
	
	ctrl.setMovementMode(MVT_MODE_IDLE);
	comm.free();
	
	return;
}

void treatData(uint8_t *data){
	#ifdef DEBUG
	printf("Received command %#04x\n", data[0]);
	#endif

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
			r_buf[0] = comm.getWheelSpeed(MOTOR_A);
			r_buf[1] = comm.getWheelSpeed(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("CHKSPEED Error responding client");
			}
		break;

		case FUNC_GETWSPED:
			buf_s = sizeof(uint8_t) * 2;
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = comm.getWheelSpeed(MOTOR_A);
			r_buf[1] = comm.getWheelSpeed(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETWSPED Error responding client");
			}
		break;

		case FUNC_SLWSPEED:
			comm.setWheelSpeed(MOTOR_A, data[1]);
		break;

		case FUNC_SRWSPEED:
			comm.setWheelSpeed(MOTOR_B, data[1]);
		break;

		case FUNC_GETWMODE:
			buf_s = sizeof(uint8_t) * 2;
			r_buf = (uint8_t *)malloc(buf_s);
			r_buf[0] = comm.getWheelMode(MOTOR_A);
			r_buf[1] = comm.getWheelMode(MOTOR_B);

			ret = send(client, r_buf, buf_s, MSG_EOR);
			free(r_buf);
			if (ret == -1) {
				perror("GETWMODE Error responding client");
			}
		break;
	}
}

void print_error(char *message) {
	perror(message);
	std::fprintf(stderr, "ERROR: %s\n", message);
}
