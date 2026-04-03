#ifndef PINS_H
#define PINS_H

#include "stm32f3xx_hal.h"

extern const uint16_t BUZZER_PIN;
extern GPIO_TypeDef *const BUZZER_PORT;

extern const uint16_t BUTTON_LEFT_PIN;
extern const uint16_t BUTTON_RIGHT_PIN;
extern const uint16_t BUTTON_ENTER_PIN;
extern GPIO_TypeDef *const BUTTON_PORT;

extern const uint16_t ENCODER_CH1_PIN;
extern const uint16_t ENCODER_CH2_PIN;
extern GPIO_TypeDef *const ENCODER_PORT;

extern const uint16_t DISPLAY_SCL_PIN;
extern const uint16_t DISPLAY_SDA_PIN;
extern GPIO_TypeDef *const DISPLAY_PORT;

extern const uint16_t UART2_TX_PIN;
extern const uint16_t UART2_RX_PIN;
extern GPIO_TypeDef *const UART2_PORT;

#endif