#ifndef _SVPWM_H
#define _SVPWM_H

#include "TM4C123.h"
#include <math.h>

// SVPWM Configuration
#define VDC_BUS 24.0f          // DC bus voltage (V)
#define PWM_MAX_DUTY 100	     // Maximum duty cycle 
#define PWM_MIN_DUTY 0         // Minimum duty cycle
#define PI 3.1415f 
#define SQRT3	1.732f


typedef struct {
    float v_alpha;             // Alpha component of voltage vector
    float v_beta;              // Beta component of voltage vector
    float v_ref;         			 // Magnitude of reference voltage vector
		float v_omega;             // For Vref theta calc
    float v_theta;             // Vref angle
    uint8_t sector;            // Sector idenficatin
    float t1, t2, t0;          // Time durations for SVPWM
    uint16_t duty_a, duty_b, duty_c;  // Duty cycles for phases A, B, C
} svpwm_t;

void svpwm_init(void);
void svpwm_set_ref(float v_ref, float freq,svpwm_t* svpwm);
void svpwm_update(svpwm_t* svpwm);
svpwm_t* svpwm_get_state(void);
void svpwm_update_pwm(svpwm_t* svpwm);


#endif
