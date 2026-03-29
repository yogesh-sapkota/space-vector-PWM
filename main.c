#include <stdint.h>
#include <stdlib.h>
#include "Drivers/gpio.h"
#include "Drivers/UART.h"
#include "Drivers/PLL.h"
#include "Drivers/PWM.h"
#include "Drivers/SysTick.h"
#include "Drivers/timer.h"
#include "Drivers/SVPWM.h"
#include "TM4C123.h"


#define DEBUG
#define SOFT_START_STOP_ENABLE

#ifdef SOFT_START_STOP_ENABLE
#include "Drivers/soft_start_stop.h"
static soft_start_stop_ctrl_t ctrl;
static volatile uint8_t sw1_pressed = 0;
static volatile uint8_t sw2_pressed = 0;
#endif

/* SystemCoreClock = 80MHz */

#define DEBOUNCE_TIME 5                  // 5 ms debounce time
static volatile uint8_t buttonState = 0; //Stores current button states
static volatile uint8_t buttonPressed = 0; //Button press flag

void GPIOF_Handler(void); //Interrupt handler for GPIOF (Buttons)
void ButtonPressHandler(void);
void keyHandler(void);
void svpwm_isr_callback(void);
	

int main(void)
{
		svpwm_t* sv_pwm = svpwm_get_state();
	  pll_init();
		gpio_portf_init();
		uart0_init();
		pwm0_init();
		pwm0_enable_outputs(1);
		svpwm_init();
		//svpwm_set_ref(0.577f*VDC_BUS,60,sv_pwm);
		systick_init();

#ifdef SOFT_START_STOP_ENABLE
			soft_start_stop_ctrl_init(&ctrl,sv_pwm);
#else
		svpwm_set_ref(0.577f*VDC_BUS,60,sv_pwm);
#endif
	
		timer0A_svpwm_update_init(svpwm_isr_callback, 20000); //switching frequency = 20 kHz

		
    while(1)
    {   	
			#ifdef SOFT_START_STOP_ENABLE
				if(sw1_pressed) {
						systick_delay_ms(DEBOUNCE_TIME);
						if(~(GPIOF->DATA & 0x10) & 0x10) {
								soft_start_ctrl(&ctrl);
								GPIOF->DATA = LED_GREEN_PIN;
								systick_delay_ms(100);
								GPIOF->DATA = 0x00;
						}
						sw1_pressed = 0;
				}
				if(sw2_pressed) {
						systick_delay_ms(DEBOUNCE_TIME);
						if(~(GPIOF->DATA & 0x01) & 0x01) {
								soft_stop_ctrl(&ctrl);
								GPIOF->DATA = LED_RED_PIN;
								systick_delay_ms(100);
								GPIOF->DATA = 0x00;
						}
						sw2_pressed = 0;
				}
				#endif
				ButtonPressHandler();
				//keyHandler();
				systick_delay_ms(10);           //delay in the main loop
			
    }
		
}

#ifdef DEBUG
void GPIOF_Handler(void){
#ifdef SOFT_START_STOP_ENABLE
	if(GPIOF->MIS & 0x10)
		sw1_pressed = 1;
	if(GPIOF->MIS & 0x01)
		sw2_pressed = 1;
#else	
	
	uint8_t currentState = ~(GPIOF->DATA & 0x11); //Read the current button states(active low)
	buttonState = currentState; 									//Store the current state 
	buttonPressed = 1; 														// Set flag to indicate button is pressed, signals to the main loop from ISR
#endif	
	GPIOF->ICR |= 0x11; 													//Clear interrupt flags on both SW1 and SW2 pins
}

void ButtonPressHandler(void){
	    if(buttonPressed) {
        systick_delay_ms(DEBOUNCE_TIME);       
        uint8_t currentState = ~(GPIOF->DATA & 0x11);
        if(currentState == buttonState) {
            if(currentState & 0x10) {
                GPIOF->DATA = LED_RED_PIN;   // Turn on RED LED
								systick_delay_ms(250);
								GPIOF->DATA = 0x00;
								//uart0_tx_string("RED LED ON\r\n");
            }
            if(currentState & 0x01) {
                GPIOF->DATA = LED_BLUE_PIN;  // Turn on BLUE LED
								systick_delay_ms(250);
								GPIOF->DATA = 0x00;
								//uart0_tx_string("BLUE LED ON\r\n");
            }
        }
        buttonPressed = 0;
				
    }
}

void svpwm_isr_callback(void)
{
		#ifdef SOFT_START_STOP_ENABLE
			soft_stop_start_ctrl(&ctrl);
		#else
			svpwm_update_pwm(svpwm_get_state());
		#endif
}

//void keyHandler(void){
//		unsigned char keyPress = uart0_receive();
//		if(keyPress == 'g'){
//				//UART0_TRANSMIT(keyPress);
//				GPIOF-> DATA = LED_GREEN_PIN;       //GREEN LED ON
//				uart0_tx_string("GREEN LED ON\r\n");
//			}
//}

#endif


