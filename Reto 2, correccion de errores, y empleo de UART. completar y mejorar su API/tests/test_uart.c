// Prueba de la configuración mediante páginas de memoria que representan registros.
// No simula la lógica interna ni la temporización de la UART.
#define _GNU_SOURCE
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include "../uart.h"
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
static void map_page(uintptr_t address) {
    void *p = mmap((void *)address, 4096, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    assert(p != MAP_FAILED);
}
int main(void) {
    const uintptr_t bases[] = {0xE000C000u,0xE0010000u,0xE0078000u,0xE007C000u};
    const uint32_t rates[] = {4800,9600,19200,38400,57600,115200};
    const uint32_t dl[] = {125,71,23,11,7,4};
    const uint32_t fdr[] = {0x41,0xA1,0xA7,0x97,0x76,0x85};
    lpc_uart u;
    unsigned i,j;
    map_page(0xE002C000u); map_page(0xE01FC000u);
    for (i=0;i<4;i++) map_page(bases[i]);
    assert(uart_init(4,9600,&u)==ERR_UART_INVALID_UART && !u.configured);
    assert(uart_init(1,12345,&u)==ERR_UART_INVALID_BAUDS && !u.configured);
    assert(uart_init(1,9600,0)==ERR_UNKNOWN);
    for (i=0;i<4;i++) for(j=0;j<6;j++) {
        assert(uart_init(i,rates[j],&u)==ERR_UART_OK && u.configured);
        assert(REG(bases[i])==dl[j]);
        assert(REG(bases[i]+0x28)==fdr[j]);
        { double actual = 12000000.0 * (fdr[j] >> 4) /
              (16.0 * dl[j] * ((fdr[j] >> 4) + (fdr[j] & 15u)));
          double difference = actual > rates[j] ? actual-rates[j] : rates[j]-actual;
          assert(difference / rates[j] < 0.003); }
        assert(REG(bases[i]+0x0C)==3);
        REG(bases[i]+0x14)=1u<<5;
        uart_putChar(&u,'X'); assert(REG(bases[i])=='X');
        { uint8_t received = 0;
          assert(!uart_try_getChar(&u, &received));
          REG(bases[i]+0x14) |= 1u;
          REG(bases[i]) = 'A';
          assert(uart_try_getChar(&u, &received) && received == 'A'); }
    }
    puts("24 configuraciones y errores de entrada: correctos en registros simulados");
    return 0;
}
