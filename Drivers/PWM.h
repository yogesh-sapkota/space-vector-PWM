#ifndef _PWM_H
#define _PWM_H

#include "TM4C123.h"

enum{
	phase_A = 0,
	phase_B,
	phase_C
};
void pwm0_init(void);
void pwm0_set_duty_cycle(uint8_t phase, uint16_t duty_cycle);
void pwm0_enable_outputs(uint8_t enable);

#endif