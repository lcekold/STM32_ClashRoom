#ifndef __BUZZER_H_
#define __BUZZER_H_

#include "main.h"

#define BUZZER_PORT     GPIOA
#define BUZZER_PIN      GPIO_PIN_7

void Buzzer_On(void);
void Buzzer_Off(void);
uint8_t Buzzer_GetState(void);

#endif
