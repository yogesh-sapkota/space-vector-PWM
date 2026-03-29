#ifndef _TIMER_H
#define _TIMER_H

#include <stdint.h>
#include "TM4C123.h"

void timer0A_svpwm_update_init(void(*fptr)(void),uint32_t frequency);
void TIMER0A_Handler(void);



#endif
