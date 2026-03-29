#ifndef _SOFT_START_STOP_H
#define _SOFT_START_STOP_H

#include "SVPWM.h"
#include "PWM.h"

#define MODULATION_INDEX 	0.8f
#define RAMP_VREF_TARGET (MODULATION_INDEX * 0.577f * VDC_BUS)
#define RAMP_TIME_MS 			2000
#define RAMP_TICK_DIVIDER 20 //timer0A ISR running at 20 kHZ
#define RAMP_STEPS 				RAMP_TIME_MS

typedef enum{
	IDLE= 0,
	SOFT_START,
	RUNNING,
	SOFT_STOP
}soft_start_stop_state_t;

typedef struct{
	soft_start_stop_state_t state;
	float vref_cur; 	// Current v_ref during ramp
	float vref_target; // Target v_ref
	float vref_step;   // Increment per ramp ISR tick
	uint16_t tick_counter;       // ISR call counter for rate division
	svpwm_t* svpwm;
}soft_start_stop_ctrl_t;

void soft_start_stop_ctrl_init(soft_start_stop_ctrl_t* ctrl, svpwm_t* svpwm);
void soft_start_ctrl(soft_start_stop_ctrl_t* ctrl);
void soft_stop_ctrl(soft_start_stop_ctrl_t* ctrl);
void soft_stop_start_ctrl(soft_start_stop_ctrl_t* ctrl);
soft_start_stop_state_t soft_start_stop_ctrl_get_state(soft_start_stop_ctrl_t* ctrl);

#endif