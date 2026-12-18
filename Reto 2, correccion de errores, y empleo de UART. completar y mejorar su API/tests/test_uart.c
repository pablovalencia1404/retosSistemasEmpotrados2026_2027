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

static void reset_control_registers(void) {
    REG(0xE01FC0C4u) = 0x00FFFF00u; /* PCONP: UART apagadas */
    REG(0xE01FC1A8u) = 0xAAAAAAAAu; /* PCLKSEL0: campos a 10 */
    REG(0xE01FC1ACu) = 0xAAAAAAAAu; /* PCLKSEL1: campos a 10 */
    REG(0xE002C000u) = 0xA5A5A5A5u; /* PINSEL0 */
    REG(0xE002C004u) = 0x5A5A5A5Au; /* PINSEL1 */
}

static void check_port_setup(unsigned id) {
    static const uint32_t power_bits[] = {3u, 4u, 24u, 25u};
    static const uint32_t pin0_masks[] = {15u << 4, 3u << 30, 15u << 20, 15u};
    static const uint32_t pin0_values[] = {5u << 4, 1u << 30, 5u << 20, 10u};
    const uint32_t pclk_addr = id < 2u ? 0xE01FC1A8u : 0xE01FC1ACu;
    const uint32_t pclk_shift = id < 2u ? 6u + 2u * id : 16u + 2u * (id - 2u);
    const uint32_t pclk_mask = 3u << pclk_shift;
    const uint32_t pin0_before = 0xA5A5A5A5u;
    const uint32_t pin1_before = 0x5A5A5A5Au;
    const uint32_t pclk0_before = 0xAAAAAAAAu;
    const uint32_t pclk1_before = 0xAAAAAAAAu;
    const uint32_t pin1_mask = id == 1u ? 3u : 0u;
    const uint32_t pin1_value = id == 1u ? 1u : 0u;

    assert(REG(0xE01FC0C4u) & (1u << power_bits[id]));
    assert((REG(0xE002C000u) & pin0_masks[id]) == pin0_values[id]);
    assert((REG(0xE002C000u) & ~pin0_masks[id]) ==
           (pin0_before & ~pin0_masks[id]));
    assert((REG(0xE002C004u) & pin1_mask) == pin1_value);
    assert((REG(0xE002C004u) & ~pin1_mask) == (pin1_before & ~pin1_mask));
    assert((REG(pclk_addr) & pclk_mask) == (1u << pclk_shift));
    assert((REG(0xE01FC1A8u) & ~(id < 2u ? pclk_mask : 0u)) ==
           (pclk0_before & ~(id < 2u ? pclk_mask : 0u)));
    assert((REG(0xE01FC1ACu) & ~(id >= 2u ? pclk_mask : 0u)) ==
           (pclk1_before & ~(id >= 2u ? pclk_mask : 0u)));
    assert((REG(0xE01FC0C4u) & ~(1u << power_bits[id])) ==
           (0x00FFFF00u & ~(1u << power_bits[id])));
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
    assert(!uart_try_getChar(0, 0));
    for (i=0;i<4;i++) for(j=0;j<6;j++) {
        reset_control_registers();
        assert(uart_init(i,rates[j],&u)==ERR_UART_OK && u.configured);
        check_port_setup(i);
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
    puts("24 configuraciones UART/velocidad, selección de pines y relojes, errores, TX/RX: correctos");
    return 0;
}
