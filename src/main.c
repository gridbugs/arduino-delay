#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include "util.h"
#include "uart_bitbanged.h"
#include "adc.h"
#include "timer.h"
#include "mcp4725.h"
#include "twi.h"

#define BUF_SIZE 1024
uint8_t buf[BUF_SIZE] = {0};

int main(void) {

  ADC_init(BIT(7) | BIT(6));

  USART0_bitbanged_init();

  printf("Hello, World!\n\r");

  twi_transmit_start();
  twi_transmit_address(MCP4725_ADDR0, true);

  uint16_t input_index = 0;
  uint16_t delay = 1023;

  while (true) {
    twi_transmit_data_start(MCP4725_COMMAND_UPDATE);
    uint16_t output_index = (input_index + BUF_SIZE - delay) & 0x3ff;
    uint8_t input = (uint8_t)(ADC_read(7) >> 4);
    uint8_t output = buf[output_index];
    twi_transmit_data_end();
    twi_transmit_data_start(output);
    uint16_t output_with_feedback = (uint16_t)(input >> 1) + (uint16_t)(output >> 1);
    buf[input_index] = output_with_feedback < 255 ? output_with_feedback : 255;
    twi_transmit_data_end();
    twi_transmit_data_start(0);
    delay = ADC_read(6) >> 2; // max delay is 1023 and ADC is 12 bits
    input_index = (input_index + 1) & 0x3ff;
    twi_transmit_data_end();
  }

  twi_transmit_stop();

  return 0;
}
