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

- Si se dispone de placa, verificar la comunicación eléctrica y las seis velocidades con un receptor serie físico.
- La placa física no está disponible. Las pruebas eléctricas RS232 y el funcionamiento sobre hardware real quedan sin verificar.
- Preparar y ensayar la defensa, y publicar el repositorio en un servidor antes de compartirlo con el profesor.

Referencias: manual UM10211 del LPC23xx y especificaciones MCB2300 de Keil (cristal 12 MHz): https://www.keil.com/arm/mcb2300/specs.asp .

## Simulación en Keil µVision

Se cargaron y ejecutaron 12 ejecutables ARM, correspondientes a UART0 y UART1 con las seis velocidades del enunciado. En la ventana UART #1 para UART0 y UART #2 para UART1 se observó el texto de arranque. En varias ejecuciones también se observaron los mensajes del temporizador y el incremento del contador. Para UART1 configurada a 57600, el visor del periférico mostró DLL=7, FDR=0x76 y Baudrate=57691. La ventana serie es interna al simulador: mostrar texto no demuestra por sí solo la tolerancia de una conexión serie física ni verifica el receptor.

Durante la prueba se vio `versiÃ³n`: los mensajes con UTF-8 no coincidían con la codificación de la ventana serie. Se han dejado en ASCII para que sean legibles también en terminales sencillos; el mensaje corregido se observó en la simulación.

Para reproducir la simulación se incluyen `simulacion/reto2.uvproj` y `simulacion/compilar.ps1`. Se ha comprobado la apertura de este proyecto, la carga del ejecutable generado para UART1 a 9600 y la salida del contador en Keil. Desde PowerShell, en la carpeta del reto:

```powershell
.\simulacion\compilar.ps1 -Uart 1 -Baudios 115200
```

El script usa `clang.exe` y `ld.lld.exe` ya instalados y genera `simulacion/build/reto2.axf`. Abrir `simulacion/reto2.uvproj` en Keil, iniciar Debug (Ctrl+F5), abrir View > Serial Windows > UART #1 para UART0 o UART #2 para UART1 y ejecutar con F5. Para cambiar configuración hay que salir de Debug, volver a compilar y entrar de nuevo. Los artefactos generados quedan fuera de Git.
### Prueba de recepción

Se compiló `simulacion/prueba_rx.c` para UART1 a 9600 y se ejecutó en Keil; en la ventana Command se introdujo `S1IN = 0x41` y en UART #2 se observó `[RX:A]`. Se repitió para UART0 con `S0IN = 0x42` y en UART #1 se observó `[RX:B]`. Es una prueba de un byte en cada puerto a 9600 baudios, no una prueba de recepción a todas las velocidades ni de una conexión eléctrica.

Para reproducirla, salir de depuración y compilar:

```powershell
.\simulacion\compilar.ps1 -Uart 1 -Baudios 9600 -Recepcion
```

Iniciar Debug, abrir UART #2, ejecutar con F5 y escribir `S1IN = 0x41` en la ventana Command. Para UART0, sustituir `-Uart 1` por `-Uart 0`, abrir UART #1 y usar `S0IN = 0x42`. Para recuperar la aplicación original, repetir la compilación sin `-Recepcion`.