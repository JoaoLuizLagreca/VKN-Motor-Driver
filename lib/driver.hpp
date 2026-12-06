#pragma once

#include <gpiod.h>
#include <stdint.h>
#include "pwm.hpp"
#include <memory.h>
#include "drivermacros.h"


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
