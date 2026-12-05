#pragma once

#include <gpiod.h>
#include <stdint.h>
#include "pwm.hpp"
#include <memory.h>

#define MOTOR_A 0x00
#define MOTOR_B 0x01

#define WHEEL_MODE_IDLE  0x00
#define WHEEL_MODE_STOP  0x01
#define WHEEL_MODE_FORW  0x02
#define WHEEL_MODE_BACK  0x04

namespace motor {
	class driver {
		
		private:
			struct gpiod_chip *chip_b, *chip_c;
			struct gpiod_line *mot1_in1, *mot1_in2, *ena_1,
							  *mot2_in1, *mot2_in2, *ena_2;
			uint8_t w_mode[2];
			std::unique_ptr<motor::pwm_motor> pwm_a, pwm_b;
			std::unique_ptr<motor::pwm>		  pwmc;
			
		public:
			driver();
			
			void init();
			void free();
			void setWheelMode(int motor_id, uint8_t mode);
			uint8_t getWheelMode(int motor_id);
			void setWheelSpeed(int motor_id, uint8_t speed);
			uint8_t getWheelSpeed(int motor_id);
		  
	};
}
