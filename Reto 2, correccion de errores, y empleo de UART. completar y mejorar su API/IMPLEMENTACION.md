# Implementación y comprobaciones

El programa conserva el contador, el pulsador EINT0 y el temporizador. Por defecto utiliza UART1 a 9600 baudios, como el original. Para seleccionar otra configuración al compilar se pueden definir `DEMO_UART` y `DEMO_BAUD` (por ejemplo, `-DDEMO_UART=0 -DDEMO_BAUD=115200`).

Se emplea el cristal de 12 MHz de la MCB2370 sin PLL; el prescaler del temporizador se ajusta para conservar su escala de 1 ms. Cada UART selecciona PCLK igual a CCLK. La API ofrece inicialización, transmisión de carácter y cadena y recepción no bloqueante. Pines: UART0 P0.2/P0.3; UART1 P0.15/P0.16; UART2 P0.10/P0.11; UART3 P0.0/P0.1. La aplicación principal sigue usando la interfaz serie para sus mensajes originales.

La velocidad se calcula como `PCLK * MUL / (16 * DL * (MUL + ADD))`. Con 12 MHz el error nominal máximo de las seis configuraciones es inferior al 0,17 %. Esto no incluye la tolerancia real del oscilador.

## Comprobaciones ejecutadas

En Ubuntu, desde esta carpeta:

```sh
gcc -std=c11 -Wall -Wextra -Werror -Wno-int-to-pointer-cast uart.c tests/test_uart.c -o /tmp/reto2_test_uart
/tmp/reto2_test_uart
```

La prueba usa páginas de memoria como registros ficticios y comprueba 24 configuraciones, errores de entrada, transmisión y recepción básicas y la fórmula de velocidad. No ejecuta la lógica del periférico ni valida las señales o la velocidad real. Los fuentes C se compilaron para ARM7TDMI y el programa se enlazó con Clang y LLD ya instalados.

## Pendiente

- Ejecutar en Keil la aplicación y comprobar salida de UART0 y UART1 en las seis velocidades. La aplicación abrió pero el control de su ventana falló durante la configuración; no se ha observado salida serie.
- La placa física no está disponible. Las pruebas eléctricas RS232 y el funcionamiento sobre hardware real quedan sin verificar.
- Preparar y ensayar la defensa, y publicar el repositorio en un servidor antes de compartirlo con el profesor.

Referencias: manual UM10211 del LPC23xx y especificaciones MCB2300 de Keil (cristal 12 MHz): https://www.keil.com/arm/mcb2300/specs.asp .
