// Interfaz UART para LPC2378. Copyright 2026 Joaquín Cuéllar, Apache-2.0.
#ifndef UART_H
#define UART_H
#include <stdint.h>

enum { ERR_UART_OK = 0, ERR_UART_INVALID_UART, ERR_UART_INVALID_BAUDS, ERR_UNKNOWN };
typedef struct lpcUart {
    uint8_t uart_id;
    uint8_t configured;
    uint32_t bauds;
} lpc_uart;

// Requiere CCLK = 12 MHz (cristal de la MCB2370), sin PLL.
uint8_t uart_init(uint8_t uartId, uint32_t bauds, lpc_uart *myUart);
// Devuelve 1 al recibir un byte, 0 si no hay datos o los argumentos no son válidos.
uint8_t uart_try_getChar(lpc_uart *myUart, uint8_t *value);
void uart_print(lpc_uart *myUart, const char *myString);
void uart_putChar(lpc_uart *myUart, char s);
#endif
