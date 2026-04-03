#ifndef __MQ2_H_
#define __MQ2_H_

#include "main.h"
#include "adc.h"

#define mq2_adc hadc1

extern uint32_t MQ2_ADC_Value;
extern double MQ2_Quality;

double MQ2_Get_Value();
#endif
