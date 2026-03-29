#include "PWM.h"

#define PWM_FREQUENCY 20000    // 20kHz switching frequency
#define SYSTEM_CLOCK 80000000  // 80MHz system core CLK

void pwm0_init(void)
{
    // Enable clock to PWM0 module
    SYSCTL->RCGCPWM |= 0x01;
    // Enable clock to GPIO Port B and Port E
    SYSCTL->RCGCGPIO |= (1 << 1) | (1 << 4);  // Port B (bit 1) + Port E (bit 4)

    // Enable PWM clock divider: PWM clock = 80MHz / 2 = 40MHz
    SYSCTL->RCC |= (1 << 20);       // Enable PWM clock divider (USEPWMDIV)
    SYSCTL->RCC &= ~(0x07 << 17);   // Clear PWMDIV field
    SYSCTL->RCC |= (0x00 << 17);    // Set divider to /2 (000 = /2)

    // Wait for GPIO clocks to stabilize
    while(!(SYSCTL->PRGPIO & (1 << 1)));   // Port B ready
    while(!(SYSCTL->PRGPIO & (1 << 4)));   // Port E ready

    // --- Configure GPIO pins for PWM output ---
    // Phase A: PB6 (M0PWM0), PB7 (M0PWM1) - Generator 0
    GPIOB->AFSEL |= 0xC0;
    GPIOB->PCTL &= ~0xFF000000;
    GPIOB->PCTL |=  0x44000000;   // M0PWM0 on PB6, M0PWM1 on PB7
    GPIOB->DEN  |= 0xC0;

    // Phase B: PB4 (M0PWM2), PB5 (M0PWM3) - Generator 1
    GPIOB->AFSEL |= 0x30;
    GPIOB->PCTL &= ~0x00FF0000;
    GPIOB->PCTL |=  0x00440000;   // M0PWM2 on PB4, M0PWM3 on PB5
    GPIOB->DEN  |= 0x30;

    // Phase C: PE4 (M0PWM4), PE5 (M0PWM5) - Generator 2
    GPIOE->AFSEL |= 0x30;
    GPIOE->PCTL &= ~0x00FF0000;
    GPIOE->PCTL |=  0x00440000;   // M0PWM4 on PE4, M0PWM5 on PE5
    GPIOE->DEN  |= 0x30;

    // --- Disable all PWM generators before configuration ---
    PWM0->_0_CTL = 0x00;
    PWM0->_1_CTL = 0x00;
    PWM0->_2_CTL = 0x00;

    // Calculate load value for 20kHz in up-down (center-aligned) mode
    // PWM clock = 40MHz, up-down period = 2 * LOAD ticks
    // LOAD = PWM_clock / (2 * PWM_freq) = 40MHz / (2 * 20kHz) = 1000
    uint16_t load_value = (SYSTEM_CLOCK / 2) / (2 * PWM_FREQUENCY);  // = 1000

    // --- Configure Generator 0 (Phase A: PB6/PB7) ---
    PWM0->_0_CTL  |= 0x02;        // Up-down count mode
    PWM0->_0_LOAD  = load_value;
    PWM0->_0_GENA  = (0x02 << 4) | (0x03 << 6);  // High on CMPA-up, Low on CMPA-down
    PWM0->_0_GENB  = 0;
		PWM0->_0_DBCTL = 0x01; //Enable dead-band
		PWM0->_0_DBRISE = 40;  //Rising edge delay = 1us
		PWM0->_0_DBFALL = 40;  //Falling edge-delay = 1 us
    PWM0->_0_CMPA  = 0;    // 0% duty cycle initially

    // --- Configure Generator 1 (Phase B: PB4/PB5) ---
    PWM0->_1_CTL  |= 0x02;        // Up-down count mode
    PWM0->_1_LOAD  = load_value;
    PWM0->_1_GENA  = (0x02 << 4) | (0x03 << 6);
    PWM0->_1_GENB  = 0;
		PWM0->_1_DBCTL = 0x01; //Enable dead-band
		PWM0->_1_DBRISE = 40;  //Rising edge delay = 1us
		PWM0->_1_DBFALL = 40;  //Falling edge-delay = 1 us
    PWM0->_1_CMPA  = 0;    // 0% duty cycle initially

    // --- Configure Generator 2 (Phase C: PE4/PE5) ---
    PWM0->_2_CTL  |= 0x02;        // Up-down count mode
    PWM0->_2_LOAD  = load_value;
    PWM0->_2_GENA  = (0x02 << 4) | (0x03 << 6);
    PWM0->_2_GENB  = 0;
		PWM0->_2_DBCTL = 0x01; //Enable dead-band
		PWM0->_2_DBRISE = 40;  //Rising edge delay = 1us
		PWM0->_2_DBFALL = 40;  //Falling edge-delay = 1 us
    PWM0->_2_CMPA  = 0;    // 0% duty cycle initially

    // Enable all three generators
    PWM0->_0_CTL |= 0x01;
    PWM0->_1_CTL |= 0x01;
    PWM0->_2_CTL |= 0x01;

    // Enable all 6 PWM outputs 
    PWM0->ENABLE = 0x3F;
}

// duty_cycle: 0 to LOAD (0% to 100%)
void pwm0_set_duty_cycle(uint8_t phase, uint16_t duty_cycle)
{
    switch(phase)
    {
        case 0: PWM0->_0_CMPA = duty_cycle; break;
        case 1: PWM0->_1_CMPA = duty_cycle; break;
        case 2: PWM0->_2_CMPA = duty_cycle; break;
    }
}

//Enable/disable PWM outputs
void pwm0_enable_outputs(uint8_t enable)
{
    PWM0->ENABLE = enable ? 0x3F : 0x00;
}
