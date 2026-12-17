// Programa separado para probar recepción sin alterar la aplicación del reto.
#include <stdint.h>
#include "../uart.h"
#ifndef DEMO_UART
#define DEMO_UART 1u
#endif
#ifndef DEMO_BAUD
#define DEMO_BAUD 9600u
#endif

// El test no habilita interrupciones, pero el startup Keil comparte las
// referencias a los manejadores con la aplicación principal.
void irq_handler_c(void) { }
void fiq_handler_c(void) { for (;;) { } }

int main(void)
{
    volatile uint32_t *scs = (volatile uint32_t *)0xE01FC1A0u;
    volatile uint32_t *clksrcsel = (volatile uint32_t *)0xE01FC10Cu;
    lpc_uart uart;
    uint8_t c;
    *scs |= 1u << 5;
    while (!(*scs & (1u << 6))) {}
    *clksrcsel = 1u;
    if (uart_init(DEMO_UART, DEMO_BAUD, &uart) != ERR_UART_OK) for (;;) {}
    uart_print(&uart, "RX listo; envia caracteres: ");
    for (;;) {
        if (uart_try_getChar(&uart, &c)) {
            uart_print(&uart, "[RX:");
            uart_putChar(&uart, (char)c);
            uart_print(&uart, "]");
        }
    }
}
