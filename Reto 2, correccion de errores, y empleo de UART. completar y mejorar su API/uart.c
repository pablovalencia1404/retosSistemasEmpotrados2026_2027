// LPC2378 UART: transmisión por polling, 8 bits, sin paridad, 1 stop.
// Copyright 2026 Joaquín Cuéllar. Apache-2.0.
#include <stdint.h>
#include "lpc2378.h"
#include "uart.h"

#define REG32(addr) (*(volatile uint32_t *)(addr))
#define PCONP REG32(0xE01FC0C4u)
#define PCLKSEL1 REG32(0xE01FC1ACu)
#define UART_REG(base, offset) REG32((base) + (offset))

typedef struct { uint32_t baud; uint16_t dl; uint8_t mul, add; } baud_config;
// PCLK = 12 MHz. Datos calculados con BR = PCLK * MUL / (16 * DL * (MUL+ADD)).
static const baud_config speeds[] = {
    {4800u,125u,4u,1u}, {9600u,71u,10u,1u},
    {19200u,23u,10u,7u}, {38400u,11u,9u,7u},
    {57600u,7u,7u,6u}, {115200u,4u,8u,5u}
};
static const uint32_t bases[] = {0xE000C000u,0xE0010000u,0xE0078000u,0xE007C000u};

uint8_t uart_init(uint8_t id, uint32_t baud, lpc_uart *uart)
{
    uint32_t i, base;
    const baud_config *cfg = 0;
    if (!uart) return ERR_UNKNOWN;
    uart->configured = 0;
    uart->uart_id = id;
    uart->bauds = baud;
    if (id > 3u) return ERR_UART_INVALID_UART;
    for (i = 0; i < sizeof speeds / sizeof speeds[0]; ++i)
        if (speeds[i].baud == baud) { cfg = &speeds[i]; break; }
    if (!cfg) return ERR_UART_INVALID_BAUDS;

    // UART0 P0.2/3, UART1 P0.15/16, UART2 P0.10/11, UART3 P0.0/1.
    switch (id) {
    case 0:
        PCONP |= 1u << 3; PCLKSEL0 = (PCLKSEL0 & ~(3u << 6)) | (1u << 6);
        PINSEL0 = (PINSEL0 & ~(15u << 4)) | (5u << 4); break;
    case 1:
        PCONP |= 1u << 4; PCLKSEL0 = (PCLKSEL0 & ~(3u << 8)) | (1u << 8);
        PINSEL0 = (PINSEL0 & ~(3u << 30)) | (1u << 30);
        PINSEL1 = (PINSEL1 & ~3u) | 1u; break;
    case 2:
        PCONP |= 1u << 24; PCLKSEL1 = (PCLKSEL1 & ~(3u << 16)) | (1u << 16);
        PINSEL0 = (PINSEL0 & ~(15u << 20)) | (5u << 20); break;
    default:
        PCONP |= 1u << 25; PCLKSEL1 = (PCLKSEL1 & ~(3u << 18)) | (1u << 18);
        PINSEL0 = (PINSEL0 & ~15u) | 10u; break;
    }
    base = bases[id];
    UART_REG(base, 0x0Cu) = 0x03u; // DLAB=0 antes de deshabilitar interrupciones
    UART_REG(base, 0x04u) = 0u;
    UART_REG(base, 0x0Cu) = 0x83u;
    UART_REG(base, 0x00u) = cfg->dl & 0xFFu;
    UART_REG(base, 0x04u) = cfg->dl >> 8;
    UART_REG(base, 0x28u) = ((uint32_t)cfg->mul << 4) | cfg->add;
    UART_REG(base, 0x0Cu) = 0x03u;
    uart->configured = 1u;
    return ERR_UART_OK;
}
void uart_putChar(lpc_uart *uart, char c)
{
    uint32_t base;
    if (!uart || !uart->configured || uart->uart_id > 3u) return;
    base = bases[uart->uart_id];
    while (!(UART_REG(base, 0x14u) & (1u << 5))) {}
    UART_REG(base, 0x00u) = (uint8_t)c;
}
uint8_t uart_try_getChar(lpc_uart *uart, uint8_t *value)
{
    uint32_t base;
    if (!uart || !value || !uart->configured || uart->uart_id > 3u) return 0u;
    base = bases[uart->uart_id];
    if (!(UART_REG(base, 0x14u) & 1u)) return 0u;
    *value = (uint8_t)UART_REG(base, 0x00u);
    return 1u;
}
void uart_print(lpc_uart *uart, const char *text)
{
    if (!text) return;
    while (*text) uart_putChar(uart, *text++);
}
