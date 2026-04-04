#ifndef __FAN_H_
#define __FAN_H_

#include "main.h"

#define FAN_PORT    GPIOB
#define FAN_PIN     GPIO_PIN_7

void Fan_On(void);
void Fan_Off(void);
uint8_t Fan_GetState(void);

#endif
