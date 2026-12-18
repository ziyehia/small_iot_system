#ifndef PI_UART_H
#define PI_UART_H

#include <stdbool.h>
#include <stdint.h>

/* Appeler après l'initialisation d'USART1. */
void pi_uart_start(void);

/* Température en centièmes de degré Celsius et pression en pascals. */
void pi_uart_poll(int32_t temperature_centi, uint32_t pressure_pa, bool measurement_valid);

#endif
