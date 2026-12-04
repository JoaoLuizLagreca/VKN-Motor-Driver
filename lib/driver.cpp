#include "driver.hpp"
#include <stdio.h>
#include <iostream>
#include <stdexcept>
#include <gpiod.h>
#include <memory>
using namespace std;

#define	GPIO_B     "gpiochip1"
#define	GPIO_C     "gpiochip2"
/* GPIO Chip B */
#define LINE_ENAA  13
#define LINE_ENAB  10
#define NAME_ENAA  "Motor A Enable"
#define NAME_ENAB  "Motor B Enable"
/* GPIO Chip C*/
#define LINE_MOTA1 0
#define LINE_MOTA2 1
#define LINE_MOTB1 4
#define LINE_MOTB2 24
#define NAME_MOTA1 "Motor A Input 1"
#define NAME_MOTA2 "Motor A Input 2"
#define NAME_MOTB1 "Motor B Input 1"
#define NAME_MOTB2 "Motor B Input 2"

namespace motor {
	driver::driver() {
		w_mode[MOTOR_A] = WHEEL_MODE_IDLE;
		w_mode[MOTOR_B] = WHEEL_MODE_IDLE;
		
		return;
	}
	
	void driver::init() {
		int ret1, ret2, ret3;
		
		chip_b = gpiod_chip_open_by_name(GPIO_B);
		chip_c = gpiod_chip_open_by_name(GPIO_C);
			
		if (!chip_b || !chip_c) {
			free();
			throw std::runtime_error("Error initializing GPIO chips");
		}
		
		setup_mot1:
			mot1_in1 = gpiod_chip_get_line(chip_c, LINE_MOTA1);
			mot1_in2 = gpiod_chip_get_line(chip_c, LINE_MOTA2);
			ena_1    = gpiod_chip_get_line(chip_b, LINE_ENAA);
			if(!mot1_in1 || !mot1_in2 || !ena_1) {
				goto error_mot1;
			}
			errno = 0;
			ret1 = gpiod_line_request_output(mot1_in1, NAME_MOTA1, 0);
			ret2 = gpiod_line_request_output(mot1_in2, NAME_MOTA2, 0);
			pwm_a = std::unique_ptr<motor::pwm_motor>(new motor::pwm_motor(ena_1, NAME_ENAA));
			if(ret1 != 0 || ret2 != 0 || errno != 0){
				goto error_mot1;
			}
			goto setup_mot2;
		error_mot1:
			free();
			throw std::runtime_error("Error initializing Motor A");
		
		setup_mot2:
			mot2_in1 = gpiod_chip_get_line(chip_c, LINE_MOTB1);
			mot2_in2 = gpiod_chip_get_line(chip_c, LINE_MOTB2);
			ena_2    = gpiod_chip_get_line(chip_b, LINE_ENAB);
			if(!mot2_in1 || !mot2_in2 || !ena_2) {
				goto error_mot2;
			}
			errno = 0;
			ret1 = gpiod_line_request_output(mot2_in1, NAME_MOTB1, 0);
			ret2 = gpiod_line_request_output(mot2_in2, NAME_MOTB2, 0);
			pwm_b = std::unique_ptr<motor::pwm_motor>(new motor::pwm_motor(ena_2, NAME_ENAB));
			if(ret1 != 0 || ret2 != 0 || errno != 0){
				goto error_mot2;
			}
			goto end_setup;
		error_mot2:
			free();
			throw std::runtime_error("Error initializing Motor B");
		end_setup:
			pwmc = std::unique_ptr<motor::pwm>(new motor::pwm(*pwm_a, *pwm_b));
			pwmc->start();
			return;
	}
			
	void driver::free() {
		/* FIXME: Você não deve correr o risco de liberar ponteiros que não existem */
		gpiod_line_release(mot1_in1);
		gpiod_line_release(mot1_in2);
		gpiod_line_release(mot2_in1);
		gpiod_line_release(mot2_in2);
		pwmc->kill();
		gpiod_chip_close(chip_b);
		gpiod_chip_close(chip_c);
	}
	
	/* TODO: Movimentos devem alternar pela velocidade das rodas e não diretamente */
	
	void driver::setWheelMode(int motor_id, uint8_t mode){
		switch(motor_id) {
			case MOTOR_A:
				printf("Changing motor A mode to %d\n", mode);
				switch (mode) {
					case WHEEL_MODE_IDLE:
						gpiod_line_set_value(mot1_in1, 0);
						gpiod_line_set_value(mot1_in2, 0);
					break;
					case WHEEL_MODE_STOP:
						gpiod_line_set_value(mot1_in1, 1);
						gpiod_line_set_value(mot1_in2, 1);
					break;
					case WHEEL_MODE_FORW:
						gpiod_line_set_value(mot1_in1, 1);
						gpiod_line_set_value(mot1_in2, 0);
					break;
					case WHEEL_MODE_BACK:
						gpiod_line_set_value(mot1_in1, 0);
						gpiod_line_set_value(mot1_in2, 1);
					break;
					default:
						throw std::runtime_error("Invalid mode");
				}
			break;
			
			case MOTOR_B:
				printf("Changing motor B mode to %d\n", mode);
				switch (mode) {
					case WHEEL_MODE_IDLE:
						gpiod_line_set_value(mot2_in1, 0);
						gpiod_line_set_value(mot2_in2, 0);
					break;
					case WHEEL_MODE_STOP:
						gpiod_line_set_value(mot2_in1, 1);
						gpiod_line_set_value(mot2_in2, 1);
					break;
					case WHEEL_MODE_FORW:
						gpiod_line_set_value(mot2_in1, 1);
						gpiod_line_set_value(mot2_in2, 0);
					break;
					case WHEEL_MODE_BACK:
						gpiod_line_set_value(mot2_in1, 0);
						gpiod_line_set_value(mot2_in2, 1);
					break;
					default:
						throw std::runtime_error("Invalid mode");
				}
			break;
			
			default:
				throw std::runtime_error("Invalid motor");
		}
		
		w_mode[motor_id] = mode;
	}
	
	uint8_t driver::getWheelMode(int motor_id) {
		if (motor_id > 1 || motor_id < 0) {
			throw std::runtime_error("Invalid motor");
		}
		
		return w_mode[motor_id];
	}
	
	void driver::setWheelSpeed(int motor_id, uint8_t speed) {
		switch(motor_id) {
			case MOTOR_A:
				pwm_a->setSpeed(speed);
			break;
			case MOTOR_B:
				pwm_b->setSpeed(speed);
			break;
			default:
				throw std::runtime_error("Invalid motor");
		}
	}
	
	uint8_t driver::getWheelSpeed(int motor_id) {
		switch(motor_id) {
			case MOTOR_A:
				return pwm_a->getSpeed();
			break;
			case MOTOR_B:
				return pwm_b->getSpeed();
			break;
			default:
				throw std::runtime_error("Invalid motor");
		}
	}
	  
}

