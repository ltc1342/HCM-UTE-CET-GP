#define DS18B20_PORT GPIOA
#define DS18B20_PIN GPIO_PIN_15

#include "stm32f1xx_hal.h"

extern TIM_HandleTypeDef* Timer;

float readTemp(void);