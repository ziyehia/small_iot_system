#include "pi_uart.h"
#include "stm32f4xx_hal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern UART_HandleTypeDef huart1;

static int32_t coefficient_centi = 100;

static uint8_t pi_rx_byte;
static char pi_command[24];
static size_t pi_command_length;
static bool pi_discard_line;
static volatile bool pi_command_ready;

void pi_uart_start(void)
{
	HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(USART1_IRQn);
	HAL_UART_Receive_IT(&huart1, &pi_rx_byte, 1);
}

void USART1_IRQHandler(void)
{
	HAL_UART_IRQHandler(&huart1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart != &huart1)
	{
		return;
	}

	/* Le Pi envoie une commande et attend sa réponse avant la suivante. */
	if (!pi_command_ready)
	{
		if (pi_rx_byte == '\r' || pi_rx_byte == '\n')
		{
			if (pi_command_length > 0 || pi_discard_line)
			{
				pi_command[pi_discard_line ? 0 : pi_command_length] = '\0';
				pi_command_length = 0;
				pi_discard_line = false;
				pi_command_ready = true;
			}
		}
		else if (!pi_discard_line)
		{
			if (pi_rx_byte != '\0' && pi_command_length < sizeof pi_command - 1)
			{
				pi_command[pi_command_length++] = (char)pi_rx_byte;
			}
			else
			{
				pi_discard_line = true;
			}
		}
	}

	/* En cas d'erreur, la HAL reprend la réception dans le rappel d'erreur. */
	if (huart->ErrorCode == HAL_UART_ERROR_NONE)
	{
		HAL_UART_Receive_IT(huart, &pi_rx_byte, 1);
	}
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if (huart == &huart1)
	{
		pi_discard_line = true;
		if (huart->RxState == HAL_UART_STATE_READY)
		{
			HAL_UART_Receive_IT(huart, &pi_rx_byte, 1);
		}
	}
}

/* K et A occupent huit caractères après le préfixe, point décimal compris. */
static bool pi_format_decimal(char *reply, size_t capacity, char field, int64_t value)
{
	int64_t magnitude = value < 0 ? -value : value;
	if (magnitude >= 1000000000)
	{
		return false;
	}

	snprintf(reply, capacity, "%c=%s%ld.%04ld000000", field, value < 0 ? "-" : "",
			(long)(magnitude / 10000), (long)(magnitude % 10000));
	if (strchr(reply, '.') - reply >= 9)
	{
		return false;
	}
	memcpy(reply + 10, "\r\n", 3);
	return true;
}

static void pi_reply(const char *command, int32_t temperature_centi,
		uint32_t pressure_pa, bool measurement_valid)
{
	char reply[24] = "ERR\r\n";

	if (strcmp(command, "GET_T") == 0 && measurement_valid &&
			temperature_centi >= -9999 && temperature_centi <= 9999)
	{
		long magnitude = temperature_centi < 0 ? -temperature_centi : temperature_centi;
		snprintf(reply, sizeof reply, "T=%c%02ld.%02ld_C\r\n",
				temperature_centi < 0 ? '-' : '+', magnitude / 100, magnitude % 100);
	}
	else if (strcmp(command, "GET_P") == 0 && measurement_valid && pressure_pa <= 999999)
	{
		snprintf(reply, sizeof reply, "P=%06luPa\r\n", (unsigned long)pressure_pa);
	}
	else if (strncmp(command, "SET_K=", 6) == 0)
	{
		const char *value = command + 6;
		const char *digits = value + (*value == '+' || *value == '-');
		char *end;
		long scaled = strtol(value, &end, 10);
		if (*digits >= '0' && *digits <= '9' && *end == '\0' &&
				scaled >= -999999 && scaled <= 9999999)
		{
			coefficient_centi = (int32_t)scaled;
			strcpy(reply, "SET_K=OK\r\n");
		}
	}
	else if (strcmp(command, "GET_K") == 0)
	{
		if (!pi_format_decimal(reply, sizeof reply, 'K', (int64_t)coefficient_centi * 100))
		{
			strcpy(reply, "ERR\r\n");
		}
	}
	else if (strcmp(command, "GET_A") == 0 && measurement_valid)
	{
		if (!pi_format_decimal(reply, sizeof reply, 'A', (int64_t)temperature_centi * coefficient_centi))
		{
			strcpy(reply, "ERR\r\n");
		}
	}

	HAL_UART_Transmit(&huart1, (uint8_t *)reply, (uint16_t)strlen(reply), 20);
}

void pi_uart_poll(int32_t temperature_centi, uint32_t pressure_pa, bool measurement_valid)
{
	if (pi_command_ready)
	{
		char command[sizeof pi_command];
		strcpy(command, pi_command);
		pi_command_ready = false;
		pi_reply(command, temperature_centi, pressure_pa, measurement_valid);
	}
}
