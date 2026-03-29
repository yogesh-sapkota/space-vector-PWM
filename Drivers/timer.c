#include "timer.h"

static void (*svpwm_update_fptr)(void) = 0;

void timer0A_svpwm_update_init(void(*fptr)(void),uint32_t F_SW){
		SYSCTL->RCGCTIMER |= 0x01;     // Enable TIMER0 clock
		svpwm_update_fptr = fptr;
		TIMER0->CTL &= ~0x01;         // Disable TIMER0A
		TIMER0->CFG = 0x00;                 // 32-bit mode
		TIMER0->TAMR |= 0x02;				       //Periodic mode
		TIMER0->TAILR = (80000000/F_SW)-1; // Reload value--interrupt period
		TIMER0->TAPR = 0;              // 80 MHz Timer0A
		TIMER0->ICR = 1;               // Clear timeout flag
		TIMER0->IMR |= 0x01;       // Enable timeout interrupt
		TIMER0->CTL |= 0x01;       // Enable Timer
		NVIC->ISER[0] |= (1 << 19);    // Enable IRQ 19 (TIMER0A)	
		//priority
		TIMER0->CTL |= 0x01;       // Enable Timer
		
	
}

void TIMER0A_Handler(){
	TIMER0->ICR = 1; 		//clear interrupt flag
	svpwm_update_fptr();
}
