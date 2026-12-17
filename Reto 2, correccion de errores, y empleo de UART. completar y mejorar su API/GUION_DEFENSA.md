# Guion de defensa — reto 2

Este documento es una guía para estudiar y adaptar a tu experiencia. La defensa es individual; explica con honestidad cómo has trabajado y qué ayuda has utilizado si te preguntan. Las pruebas sin placa se presentan como simulaciones.

## 0–2 min: problema y objetivo

El montaje tenía un microcontrolador LPC2378. Su comunicación serie estaba incompleta: solo se contemplaba UART1 y dos velocidades. El encargo pide reparar la comunicación, permitir UART0 a UART3 y, como mínimo, 4800, 9600, 19200, 38400, 57600 y 115200 baudios. El enunciado permite centrar las pruebas de las conexiones serie disponibles en UART0 y UART1.

La UART transforma bytes en señales serie y viceversa. RS232 define la interfaz eléctrica externa; configurar registros de una UART no garantiza por sí solo que el adaptador y el cableado RS232 funcionen.

## 2–6 min: diagnóstico del punto de partida

1. `uart_init` solo seleccionaba los pines de UART1 y `checkBauds` aceptaba dos velocidades.
2. Aunque una validación fallara, se llamaba a `configureUart`; además se ignoraba su valor de retorno. El resultado podía no representar correctamente el estado.
3. En 115200 se configuraba el divisor fraccionario, pero después se escribía `0x10` sobre U1FDR, sobrescribiendo ese ajuste.
4. El programa original no fija explícitamente el reloj de la UART. Tras reset se parte del oscilador interno nominal de 4 MHz; no se pueden usar divisores calculados suponiendo sin comprobar otro reloj.
5. La conversión de un contador de 0 a 255 reservaba solo tres bytes: los números de tres cifras requieren un cuarto byte para el terminador. La transmisión podía leer más allá de la cadena.
6. En Keil, los caracteres acentuados de los mensajes originales aparecieron mal por la interpretación de la codificación. Se optó por mensajes ASCII para que sean legibles también en terminales sencillos. No atribuir automáticamente todos los caracteres extraños al mismo fallo.

Enseña `ANALISIS.md`, el historial y la diferencia entre diagnóstico por lectura y comportamiento observado. Las notas iniciales describen el estado antes de implementar las correcciones.

## 6–11 min: solución

- La API conserva `uart_init`, `uart_putChar` y `uart_print` e incorpora `uart_try_getChar`, de recepción no bloqueante. La estructura guarda puerto, velocidad y si está configurado.
- Antes de tocar registros se valida el identificador de puerto y la velocidad. Los errores se devuelven al llamador.
- Para cada UART se activa su alimentación, se selecciona su reloj y se configuran pines TX y RX: UART0 P0.2/P0.3; UART1 P0.15/P0.16; UART2 P0.10/P0.11; UART3 P0.0/P0.1. Cada función alternativa debe justificarse con el manual del LPC23xx. Los pines pueden compartir funciones con otros periféricos.
- La trama utilizada es 8 bits, sin paridad y un bit de parada (8N1). Se usa espera activa para transmitir; la recepción se consulta sin bloquear.
- La MCB2370 utiliza un cristal principal de 12 MHz. Se selecciona esa fuente sin PLL y PCLK igual a CCLK para las UART. El temporizador de la aplicación cambia su prescaler de 3999 a 11999 para conservar 1 ms por cuenta y mantener el comportamiento de partida. La selección de reloj supone esa placa y el estado de arranque descrito en el proyecto.
- Los divisores se han elegido para aproximar las seis velocidades. Fórmula: baudios = PCLK × MULVAL / [16 × DL × (MULVAL + DIVADDVAL)]. Por ejemplo, a 57600: PCLK=12 MHz, DL=7, MULVAL=7 y DIVADDVAL=6; el resultado teórico es aproximadamente 57692,3 baudios, un error nominal de 0,16 %. Keil mostró 57691 en su visor.
- La aplicación del reto mantiene UART1 a 9600 por defecto, el contador y las interrupciones del montaje. Las opciones de compilación permiten escoger puerto y velocidad para ensayar sin cambiar el valor por defecto.

## 11–16 min: demostración y pruebas

1. Abre `simulacion/reto2.uvproj` en Keil y compila con F7. ARMCC V5.06 update 6 compila el proyecto principal con cero errores y cero avisos tras especificar `Reset_Handler` como punto de entrada. La simulación previa mostró la salida de UART1 a 9600 en UART #2. Puede aparecer el aviso de evaluación de Keil.
2. Para la matriz UART0/UART1 × seis velocidades, explica que se generaron ejecutables con `simulacion/compilar.ps1` usando Clang y se cargaron en el simulador de Keil; se observó el texto de inicio. No atribuyas esos 12 binarios al compilador ARMCC.
3. Para la imagen UART1 a 57600 generada con `simulacion/compilar.ps1` y cargada en Keil, mostrar Peripherals > UART > UART1: DLL=7, FDR=0x76 y Baudrate=57691. No presentar esto como una medida de osciloscopio o receptor físico.
4. Para la recepción nativa con ARMCC, abre `simulacion/reto2_rx.uvproj`, compila con F7, inicia Debug, ejecuta con F5 y abre UART #2. En Command introduce `S1IN = 0x41` y después `S1IN = 0x42`; aparecen `[RX:A]` y `[RX:B]`. Para UART0, la prueba anterior con Clang y el simulador de Keil usó `S0IN = 0x42` y UART #1, con resultado `[RX:B]`. Es un programa separado y no cambia la aplicación del reto.
5. Las pruebas automáticas de `tests/test_uart.c` usan memoria como registros ficticios. Cubren 24 configuraciones y errores, pero no simulan el periférico real ni demuestran tiempos eléctricos. Enseñar el comando reproducible de `IMPLEMENTACION.md`.

Ten preparados ambos proyectos y ensaya la navegación. Tras la prueba RX, abre `simulacion/reto2.uvproj` para volver a la aplicación principal.

## 16–18 min: dificultades y límites

La velocidad depende tanto de la frecuencia del reloj como del divisor; fijar un número sin conocer la frecuencia puede fallar. El simulador permitió ejecutar el código ARM y comprobar el flujo; la ventana serie no es un receptor físico independiente. Keil mostró además un problema de codificación de acentos. No hay placa disponible: no se han probado el cable, los niveles RS232, los márgenes de reloj reales ni una comunicación física. La recepción se comprobó a 9600 en UART1 con ARMCC nativo y en UART0 con un ejecutable Clang cargado en Keil. UART2 y UART3 se han verificado mediante configuración y pruebas de registros ficticios, no por una conexión real.

## 18–20 min: preguntas previsibles

**¿Por qué no utilizar siempre el oscilador de 4 MHz?** Con la restricción del divisor fraccionario, las combinaciones válidas a esa frecuencia no dan una aproximación adecuada a 115200. El cristal de la placa proporciona 12 MHz y permite seleccionar divisores con error nominal pequeño.

**¿Por qué configurar DLAB?** Permite acceder a los registros de divisor que comparten direcciones con registros de datos e interrupciones. Después se vuelve a desactivar.

**¿Qué implica una transmisión bloqueante?** La función espera a que el registro de transmisión esté preparado; es sencilla, pero mientras espera el procesador no hace otras tareas. Una alternativa sería una cola e interrupciones.

**¿Qué significa el error de baudios?** Es la diferencia entre la velocidad calculada y la solicitada, dividida por la solicitada. La tolerancia del cristal y del otro extremo se añaden al considerar un sistema real.

**¿Cómo se ha organizado el trabajo?** Describe tu participación real, la revisión del código, las pruebas que hayas repetido y las herramientas empleadas. No atribuyas a otras personas trabajo que no realizaron ni presentes como propios pasos que no puedas explicar.

**¿Qué se probaría con la placa?** UART0 y UART1 a las seis velocidades, con el terminal y el cableado correctos, tanto envío como recepción, además de verificar parámetros de trama, temporización y comportamiento de las interrupciones.

## Referencias

- Enunciado original: https://codeberg.org/gentooza/retosSistemasEmpotrados2026_2027
- Manual LPC23xx UM10211: https://www.nxp.com/docs/en/user-guide/UM10211.pdf
- Placa MCB2300: https://www.keil.com/arm/mcb2300/specs.asp
- Simulación serie en µVision: https://www.keil.com/support/man/docs/uv4/uv4_sm_uartcommunication.asp
