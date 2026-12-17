# Análisis inicial del reto 2

## Objetivo

Recuperar la comunicación serie y diseñar una interfaz para las UART 0 a 3 del LPC2378. Deben comprobarse las velocidades 4800, 9600, 19200, 38400, 57600 y 115200 baudios; el enunciado permite limitar las pruebas físicas a UART0 y UART1.

## Hallazgos por lectura del código original

- `uart_init` únicamente selecciona los pines de UART1; las demás UART devuelven un error.
- `checkBauds` admite únicamente 9600 y 115200.
- `uart_init` llama a `configureUart` incluso cuando la validación falla y no devuelve el resultado de esta última. El estado comunicado y la configuración efectiva pueden discrepar.
- En el caso de 115200, `U1FDR` se modifica y luego se sobrescribe con `0x10`, perdiendo la configuración anterior. Para cuantificar el efecto hay que determinar el reloj efectivo del periférico.
- La configuración y la tabla de velocidades están definidas en la cabecera; conviene separar interfaz e implementación.
- `uint8_tToString` reserva tres bytes, pero los valores de tres cifras requieren cuatro incluyendo el terminador nulo; transmitir esa cadena puede leer memoria fuera del array.

Estos hallazgos son estáticos: todavía no se ha compilado ni comprobado el comportamiento en la placa.

## Trabajo pendiente

1. Consultar el manual del LPC2378 y el esquema de la MCB2300 para relojes, alimentación, registros y selección de pines.
2. Definir los contratos de inicialización, transmisión y errores; implementar las cuatro UART y los divisores de velocidad.
3. Preparar pruebas reproducibles para casos válidos, errores y cálculos; compilar para ARM.
4. Probar UART0 y UART1 en placa, en las seis velocidades, documentando equipo, configuración y resultados observados.
5. Preparar una explicación comprensible del proceso, dificultades y resultado para una defensa de 20 minutos.
