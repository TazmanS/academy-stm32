#include "pins.h"

const uint16_t BUZZER_PIN = GPIO_PIN_6;
GPIO_TypeDef *const BUZZER_PORT = GPIOB;

const uint16_t BUTTON_LEFT_PIN = GPIO_PIN_5;
const uint16_t BUTTON_RIGHT_PIN = GPIO_PIN_6;
const uint16_t BUTTON_ENTER_PIN = GPIO_PIN_7;
GPIO_TypeDef *const BUTTON_PORT = GPIOA;

const uint16_t ENCODER_CH1_PIN = GPIO_PIN_0;
const uint16_t ENCODER_CH2_PIN = GPIO_PIN_1;
GPIO_TypeDef *const ENCODER_PORT = GPIOA;

const uint16_t DISPLAY_SCL_PIN = GPIO_PIN_8;
const uint16_t DISPLAY_SDA_PIN = GPIO_PIN_9;
GPIO_TypeDef *const DISPLAY_PORT = GPIOB;

const uint16_t UART2_TX_PIN = GPIO_PIN_2;
const uint16_t UART2_RX_PIN = GPIO_PIN_3;
GPIO_TypeDef *const UART2_PORT = GPIOA;