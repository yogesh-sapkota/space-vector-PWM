#include "SVPWM.h"
#include "PWM.h"

#define Ts (1.0f / 20000.0f)    // Switching period = 1/20kHz = 50us
#define PWM_LOAD 1000            // Must match load_value in PWM.c

static svpwm_t svpwm_state;

svpwm_t* svpwm_get_state(void)
{
    return &svpwm_state;
}

void svpwm_init(void)
{
    // Initialize SVPWM state to zero
    svpwm_state.v_alpha = 0.0f;
    svpwm_state.v_beta = 0.0f;
    svpwm_state.v_ref = 0.0f;
    svpwm_state.v_omega = 0.0f;
    svpwm_state.v_theta = 0.0f;
    svpwm_state.sector = 1;
    svpwm_state.t1 = 0.0f;
    svpwm_state.t2 = 0.0f;
    svpwm_state.t0 = 0.0f;
    svpwm_state.duty_a = 0;
    svpwm_state.duty_b = 0;
    svpwm_state.duty_c = 0;

    // Initialize PWM with 0% duty cycle
    pwm0_set_duty_cycle(phase_A, 0);  
    pwm0_set_duty_cycle(phase_B, 0); 
    pwm0_set_duty_cycle(phase_C, 0);  
}

//References:
// PWM, Chapter 7, SH KIM Electric Motor Controls
// Project #2: Space Vector PWM Inverter, Jin-Woo Jung

/*
1. Calculate Vref, Va, Vb, theta
2. Sector identification
3. Calculate T1,T2 and T0 and determine switching time for each transistor
*/

// For open loop control
void svpwm_set_ref(float vref_in, float freq_in, svpwm_t* svpwm){
    svpwm->v_ref = vref_in;
    svpwm->v_omega = 2.0f * PI * freq_in;
}

void svpwm_update_pwm(svpwm_t* svpwm){

    //1. Increment angle of Vref
    svpwm->v_theta += svpwm->v_omega * Ts;
    if(svpwm->v_theta >= 2.0f * PI)
        svpwm->v_theta -= 2.0f * PI;

    //2. Sector identification (1-6)
    svpwm->sector = (int)(svpwm->v_theta / (PI / 3.0f)) + 1;
    if(svpwm->sector > 6) svpwm->sector = 6;  // Clamp to valid range
    float theta_prime = svpwm->v_theta - (svpwm->sector - 1) * (PI / 3.0f);

    //3. Compute T1, T2, T0
    float k = Ts * svpwm->v_ref / ((2.0f / 3.0f) * VDC_BUS);
    float T1 = k * sinf((PI / 3.0f) - theta_prime);
    float T2 = k * sinf(theta_prime);
    float T0 = Ts - (T1 + T2);

    // Clamp T0 to prevent negative values (over-modulation)
    if(T0 < 0.0f) {
        float scale = Ts / (T1 + T2);
        T1 *= scale;
        T2 *= scale;
        T0 = 0.0f;
    }

    svpwm->t1 = T1;
    svpwm->t2 = T2;
    svpwm->t0 = T0;

    float Ta, Tb, Tc;

    //4. Compute ON time for each phase (normalized 0.0 to 1.0)
    switch(svpwm->sector)
    {
        case 1:
            Ta = (T1 + T2 + T0/2) / Ts;
            Tb = (T2 + T0/2) / Ts;
            Tc = (T0/2) / Ts;
            break;
        case 2:
            Ta = (T1 + T0/2) / Ts;
            Tb = (T1 + T2 + T0/2) / Ts;
            Tc = (T0/2) / Ts;
            break;
        case 3:
            Ta = (T0/2) / Ts;
            Tb = (T1 + T2 + T0/2) / Ts;
            Tc = (T2 + T0/2) / Ts;
            break;
        case 4:
            Ta = (T0/2) / Ts;
            Tb = (T1 + T0/2) / Ts;
            Tc = (T1 + T2 + T0/2) / Ts;
            break;
        case 5:
            Ta = (T2 + T0/2) / Ts;
            Tb = (T0/2) / Ts;
            Tc = (T1 + T2 + T0/2) / Ts;
            break;
        case 6:
            Ta = (T1 + T2 + T0/2) / Ts;
            Tb = (T0/2) / Ts;
            Tc = (T1 + T0/2) / Ts;
            break;
        default:
            Ta = 0.0f; Tb = 0.0f; Tc = 0.0f;
            break;
    }

    //5. Convert normalized duty (0.0-1.0) to compare values and write to PWM
    svpwm->duty_a = (uint16_t)(Ta * PWM_LOAD);
    svpwm->duty_b = (uint16_t)(Tb * PWM_LOAD);
    svpwm->duty_c = (uint16_t)(Tc * PWM_LOAD);

    pwm0_set_duty_cycle(phase_A, svpwm->duty_a);  
    pwm0_set_duty_cycle(phase_B, svpwm->duty_b);  
    pwm0_set_duty_cycle(phase_C, svpwm->duty_c);  
}
