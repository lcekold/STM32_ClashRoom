#include "mq2.h"

 uint32_t MQ2_ADC_Value;
 double MQ2_Quality;

double MQ2_Get_Value()
{
	HAL_ADC_Start(&mq2_adc);    
    HAL_ADC_PollForConversion(&mq2_adc,1);
    MQ2_ADC_Value = HAL_ADC_GetValue(&mq2_adc);
	MQ2_Quality = MQ2_ADC_Value*100.0f/4096;
	return MQ2_Quality;
}

