# Control de nivel de un tanque con histeresis (NUCLEO-F446RE)

Josue Hiraldo - Matricula 20240705 - Microcontroladores, ITLAVIRTUAL (proyecto final individual)

Simula el control de nivel de un tanque de agua. Un sensor ultrasonico HC-SR04, fijo y apuntando a una
superficie plana (un carton que se acerca o se aleja), mide la distancia que representa el nivel del agua. El
programa la convierte en un porcentaje, decide con histeresis si una bomba debe estar encendida o apagada, activa
alarmas y se configura por teclado y por UART. Un segundo modo calcula el nivel por software para que el control
se cierre solo.

Tema aprobado por el profesor por mensaje de Teams. La propuesta enviada esta en `docs/`.

## Plataforma

- Placa: NUCLEO-F446RE (STM32F446RE).
- Reloj: HSI 16 MHz -> PLL -> 84 MHz. Base de tiempo de 1 ms con TIM6.
- IDE: STM32CubeIDE 2.2.0 + STM32CubeMX (HAL). Sin bibliotecas de terceros para los dispositivos.
- Sin retardos bloqueantes: las tareas corren por plazos en el bucle principal y las interrupciones solo guardan
  datos. El analisis de comandos se hace en el bucle principal.

## Funciones y estado

| Funcion | Recurso | Estado |
| --- | --- | --- |
| Medicion cada 100 ms, mediana de 5, sin eco = SIN LECTURA | TIM3: PWM para TRIG y captura para ECHO | Probado en la placa (P1, P3) |
| Nivel % = (Dvacio - d) / (Dvacio - Dlleno), de 0 a 100 | calculo | Probado en PC y en la placa (P1) |
| Bomba con histeresis (enciende <= 30 %, apaga >= 80 %) | calculo + LED | Probado en PC y en la placa (P2) |
| Alarmas: critico (< 10 %), desborde (> 95 %), sin lectura | calculo + LED | Probado en PC y en la placa (P1, P2, P3) |
| Telemetria cada 1 s | UART con interrupciones y buffer circular | Probado en la placa (P1, P2, P3) |
| Comandos STATUS, MODE, LOW, HIGH, EMPTY, FULL | UART | Probado en la placa (ver evidencias) |
| Valvula (servo) | TIM2 PWM | Pendiente |
| LCD 16x2 por I2C | I2C1 | Pendiente |
| Teclado 4x4 (modo, calibracion, umbrales) | GPIO | Pendiente |
| Modo simulacion con potenciometro | ADC con interrupcion | Pendiente |

## Mapa de pines

| Funcion | Pin | Recurso |
| --- | --- | --- |
| UART (puerto virtual del ST-LINK) | PA2 TX, PA3 RX | USART2, 115200 8N1 |
| LCD I2C | PB8 SCL, PB9 SDA | I2C1 |
| Servo (valvula) | PA5 (D13) | TIM2 canal 1, PWM de 20 ms |
| HC-SR04 ECHO | PA6 | TIM3 canal 1, captura (divisor de 1 k / 2 k a 3,3 V) |
| HC-SR04 TRIG | PA7 | TIM3 canal 2, PWM (12 us cada 100 ms) |
| Potenciometro | PA0 | ADC1 canal 0 |
| Teclado, filas | PB10, PA8, PA9, PC7 | salidas |
| Teclado, columnas | PB0, PC1, PC0, PB6 | entradas con pull-up |
| LED RGB | PB13 rojo, PB14 verde, PB15 azul | salidas |
| Boton B1 | PC13 | EXTI |

El servo se alimenta con 5 V de una fuente externa con la tierra comun a la placa.
LED RGB: verde en reposo, azul con la bomba encendida, rojo con cualquier alarma.

## Temporizadores

| Temporizador | Configuracion | Uso |
| --- | --- | --- |
| TIM2 | PSC 83, ARR 19999 | PWM del servo: periodo de 20 ms, pulso de 1000 a 2000 us |
| TIM3 | PSC 167, ARR 49999 (2 us por cuenta, 100 ms) | TRIG por PWM (canal 2) y ECHO por captura (canal 1) |
| TIM6 | PSC 83, ARR 999 | Base de tiempo de 1 ms |

## Estructura del codigo

Todo el codigo propio esta en `ProyectoFinal/Core`. Los archivos de CubeMX (`main.c`, `tim.c`, `usart.c`, ...) solo
tienen agregadas las llamadas a `App_Init()` y `App_Run()` dentro de los bloques `USER CODE`.

| Archivo | Funcion |
| --- | --- |
| `app.c` | Bucle cooperativo: consola, sensor, LED, telemetria |
| `control.c` | Nivel, bomba con histeresis, alarmas, mediana (puro, probado en PC) |
| `settings.c` | Parametros ajustables y sus reglas de validacion (puro) |
| `cmd.c`, `line.c`, `fmt.c` | Comandos, armado de lineas, formato de texto (puros) |
| `hcsr04.c` | Driver del sensor con TIM3 |
| `console.c`, `ringbuf.c` | UART con interrupciones y buffer circular |
| `tick.c`, `sched.c`, `tim_callbacks.c` | Base de tiempo, plazos sin deriva, reparto de callbacks |
| `rgb.c` | LED RGB |

## Compilar y cargar

1. Abrir STM32CubeIDE, `File > Open Projects from File System` y elegir la carpeta `ProyectoFinal`.
2. Compilar con el martillo (`Build`). Debe terminar sin errores ni advertencias.
3. Conectar la placa por USB y cargar con `Run`.
4. Abrir un terminal serie a 115200 8N1 en el puerto del ST-LINK.

## Protocolo UART

Telemetria cada segundo y como respuesta a `STATUS`:

```
t=1200;DIST=18.0;LVL=48;PUMP=ON;MODE=REAL;ALM=0
```

| Campo | Significado |
| --- | --- |
| `t` | milisegundos desde el arranque |
| `DIST` | distancia en cm con un decimal, o `---` si no hay lectura |
| `LVL` | nivel en porcentaje (0 si no hay lectura) |
| `PUMP` | `ON` u `OFF` |
| `MODE` | `REAL` o `SIM` |
| `ALM` | 0 sin alarma, 1 nivel critico, 2 riesgo de desborde, 3 sin lectura |

Comandos (mayusculas, un solo espacio, numeros de 1 a 3 digitos):

| Comando | Efecto | Rango |
| --- | --- | --- |
| `STATUS` | responde la linea de estado y `OK` | - |
| `MODE REAL` / `MODE SIM` | cambia de modo | - |
| `LOW n` | umbral de encendido de la bomba, en % | 10 a 94, menor que HIGH |
| `HIGH n` | umbral de apagado de la bomba, en % | 11 a 95, mayor que LOW |
| `EMPTY n` | distancia con el tanque vacio, en cm | 10 a 200, mayor que FULL |
| `FULL n` | distancia con el tanque lleno, en cm | 2 hasta EMPTY - 1 |

Respuestas: `OK`, `ERR 1` (comando desconocido) y `ERR 2` (valor fuera de rango o argumentos que sobran). Un
comando invalido no detiene nada.

## Pruebas

- En el PC: `tests/test_core.c` prueba los modulos puros. Ver `tests/README.md`.
- En la placa: las pruebas P1 a P5 de la propuesta, con sus datos en `docs/metricas/` y capturas en
  `docs/evidencias/`.

| Prueba | Estado | Resultado |
| --- | --- | --- |
| P1 medicion con regla a 5, 10, 15, 20 y 25 cm | Hecha | Error medio maximo de 0,56 cm |
| P2 la bomba enciende y apaga en los umbrales | Hecha | Histeresis correcta; un evento sin explicar (ver resultados) |
| P3 sensor tapado o sin eco | Hecha | SIN LECTURA en menos de 1 s, el sistema sigue activo y se recupera |
| P4 comandos validos e invalidos | Parcial | Probados en la placa; falta repetir con todos los comandos y el modo SIM |
| P5 modo simulacion con consumo variable | Pendiente | |

Detalle y tablas en `docs/metricas/resultados_P1_P2_P3.md`.

## Evidencias

- `docs/evidencias/b1_consola_comandos.png`: comandos validos e invalidos por UART.
- `docs/metricas/`: registros de la terminal de las pruebas P1, P2 y P3 y su resumen.
