#include "soft_start_stop.h"

void soft_start_stop_ctrl_init(soft_start_stop_ctrl_t* ctrl, svpwm_t* svpwm){
	ctrl->vref_cur = 0.0f;
	ctrl->vref_target = RAMP_VREF_TARGET;
	ctrl->vref_step = RAMP_VREF_TARGET/(float)RAMP_STEPS;
	ctrl->tick_counter = 0;
	ctrl->svpwm = svpwm;
	ctrl->state = IDLE;
}

void soft_start_ctrl(soft_start_stop_ctrl_t* ctrl){
	if(ctrl->state == IDLE){
		ctrl->state = SOFT_START;
		ctrl->vref_cur = 0.0f;
	}

}
void soft_stop_ctrl(soft_start_stop_ctrl_t* ctrl){
	if(ctrl->state == SOFT_START || ctrl->state == RUNNING){
		ctrl->state = SOFT_STOP;
	}
}

soft_start_stop_state_t soft_start_stop_ctrl_get_state(soft_start_stop_ctrl_t* ctrl){
	return ctrl->state;
}

void soft_stop_start_ctrl(soft_start_stop_ctrl_t* ctrl){
	svpwm_update_pwm(ctrl->svpwm);
	
	ctrl->tick_counter++;
	if(ctrl->tick_counter < RAMP_TICK_DIVIDER)
		return;
	ctrl->tick_counter = 0;
	
	switch(ctrl->state){
		case IDLE:
			break;
		
		case SOFT_START:
			ctrl->vref_cur += ctrl->vref_step;
			if(ctrl->vref_cur > ctrl->vref_target){
				ctrl->vref_cur = ctrl->vref_target;
				ctrl->state = RUNNING;
			}
			svpwm_set_ref(ctrl->vref_cur,60,ctrl->svpwm);
			break;
		
		case RUNNING:
			break;
		
		case SOFT_STOP:
			ctrl->vref_cur -= ctrl->vref_step;
			if(ctrl->vref_cur < 0){
				ctrl->vref_cur = 0.0f;
				ctrl->state = IDLE;
				
				pwm0_set_duty_cycle(phase_A,0);
				pwm0_set_duty_cycle(phase_B,0);
				pwm0_set_duty_cycle(phase_C,0);
			}
			svpwm_set_ref(ctrl->vref_cur,60,ctrl->svpwm);
			break;
	}

}
