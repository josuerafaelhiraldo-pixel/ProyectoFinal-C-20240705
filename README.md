# Control de nivel de un tanque con histeresis (NUCLEO-F446RE)

Josue Hiraldo - Matricula 20240705 - Microcontroladores, ITLAVIRTUAL (proyecto final individual)

Simula el control de nivel de un tanque de agua. Un sensor ultrasonico HC-SR04, fijo y apuntando a una
superficie plana (un carton que se acerca o se aleja), mide la distancia que representa el nivel del agua. El
programa la convierte en un porcentaje, decide con histeresis si una bomba debe estar encendida o apagada, la
indica con un LED y con un servo que hace de valvula, activa alarmas y se configura por teclado y por UART. Un
segundo modo calcula el nivel por software para que el control se cierre solo.

Tema aprobado por el profesor por mensaje de Teams (`docs/evidencias/aprobacion_profesor.png`). La propuesta
enviada esta en `docs/Propuesta_proyecto_final_20240705.pdf`.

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
| Bomba con histeresis (enciende <= 30 %, apaga >= 80 %) | calculo + LED + servo | Probado en PC y en la placa (P2, P5) |
| Alarmas: critico (< 10 %), desborde (> 95 %), sin lectura | calculo + LED + LCD | Probado en PC y en la placa (P1, P2, P3, P5) |
| Telemetria cada 1 s | UART con interrupciones y buffer circular | Probado en la placa |
| Comandos STATUS, MODE, LOW, HIGH, EMPTY, FULL | UART | Probado en la placa (P4) |
| Valvula (servo) que sigue a la bomba | TIM2 PWM | Probado en la placa (modo SIM) |
| LCD 16x2 por I2C | I2C1 con interrupciones | Probado en la placa |
| Teclado 4x4 (modo, calibracion, umbrales con validacion) | GPIO | Probado en la placa |
| Modo simulacion con potenciometro | ADC1 con interrupcion | Probado en la placa (P5) |

## Interfaz

### Teclado

| Tecla | Efecto |
| --- | --- |
| `A` | alterna el modo REAL / SIM |
| `B` | calibracion: pide la distancia con el tanque VACIO y luego con el tanque LLENO (cm) |
| `C` | umbrales de la bomba: pide el BAJO y luego el ALTO (%) |
| `D` | alterna entre la pantalla de medicion y la de configuracion |
| `0` a `9` | digitos (hasta 3) |
| `#` | confirma; sin digitos conserva el valor actual |
| `*` | cancela la edicion |

Los dos valores de cada ajuste se validan juntos al confirmar el segundo: si no cumplen las reglas no cambia
ninguno y el LCD muestra `VALOR INVALIDO`. Mientras se edita, `A` a `D` no hacen nada.

### LCD 16x2

| Pantalla | Linea 1 | Linea 2 |
| --- | --- | --- |
| Medicion | `N:48% D:18.0cm` (o `N:--% D:---`) | `B:ON R` y el nombre de la alarma (`CRITICO`, `DESBORDE`, `SIN LECT`) |
| Configuracion | `Vac:30 Lle:5` | `Bajo:30 Alto:80` |
| Edicion | por ejemplo `VACIO cm 10-200` | `> 25_` y `#OK *ESC` |

En la segunda linea de la pantalla de medicion, `R` es modo REAL y `S` es modo SIM. Los mensajes (`CALIBRADO`,
`UMBRALES OK`, `VALOR INVALIDO`, `CANCELADO`) duran 1,5 s.

### LED RGB

Verde en reposo, azul con la bomba encendida y rojo con cualquier alarma.

## Modo simulacion

`MODE SIM` por UART o la tecla `A`. El nivel lo calcula el programa y arranca en 50 %:

- con la bomba encendida entra un caudal fijo de 4 % del tanque por segundo;
- el consumo lo fija el potenciometro (ADC de 12 bits en PA0) de 0 a 8 % por segundo;
- la distancia que se informa es la que mediria el sensor con ese nivel y la calibracion actual, y pasa por el
  mismo control que en modo REAL (mediana de 5, histeresis y alarmas).

## Mapa de pines

| Funcion | Pin | Recurso |
| --- | --- | --- |
| UART (puerto virtual del ST-LINK) | PA2 TX, PA3 RX | USART2, 115200 8N1 |
| LCD I2C | PB8 SCL, PB9 SDA | I2C1 |
| Servo (valvula) | PA5 (D13) | TIM2 canal 1, PWM de 20 ms |
| HC-SR04 ECHO | PA6 | TIM3 canal 1, captura (divisor de 1 k / 2 k a 3,3 V) |
| HC-SR04 TRIG | PA7 | TIM3 canal 2, PWM (12 us cada 100 ms) |
| Potenciometro | PA0 | ADC1 canal 0 |
| Teclado, filas | PB10 (D6), PA8 (D7), PA9 (D8), PC7 (D9) | salidas |
| Teclado, columnas | PB0, PC1, PC0, PB6 | entradas con pull-up |
| LED RGB | PB13 rojo, PB14 verde, PB15 azul | salidas |
| Boton B1 | PC13 | EXTI |

### Alimentacion del servo

El servo (9 g, 4,8 a 6 V) se alimenta con una fuente externa, con la tierra comun a la placa y un capacitor
de 470 uF entre su positivo y tierra, cerca del servo. El 5 V de una placa Arduino usada como fuente no alcanzaba:
el voltaje caia cuando el servo pedia corriente y se reiniciaba una y otra vez. La fuente usada marca 6,36 V en
vacio; el servo no se calienta. No se conectan entre si los 5 V de las dos placas.

## Temporizadores

| Temporizador | Configuracion | Uso |
| --- | --- | --- |
| TIM2 | PSC 83, ARR 19999 | PWM del servo: periodo de 20 ms, pulso de 1000 us (cerrada) a 2000 us (abierta) |
| TIM3 | PSC 167, ARR 49999 (2 us por cuenta, 100 ms) | TRIG por PWM (canal 2) y ECHO por captura (canal 1) |
| TIM6 | PSC 83, ARR 999 | Base de tiempo de 1 ms |

Ademas: ADC1 con interrupcion (una conversion cada 50 ms), I2C1 con interrupciones de evento y de error, y USART2
con interrupcion de recepcion.

## Estructura del codigo

Todo el codigo propio esta en `ProyectoFinal/Core`. Los archivos de CubeMX (`main.c`, `tim.c`, `usart.c`, ...) solo
tienen agregadas las llamadas a `App_Init()` y `App_Run()` dentro de los bloques `USER CODE`.

| Archivo | Funcion |
| --- | --- |
| `app.c` | Bucle cooperativo: consola, sensor, simulacion, teclas, pantalla, LED, servo, telemetria |
| `control.c` | Nivel, bomba con histeresis, alarmas, mediana (puro, probado en PC) |
| `settings.c` | Parametros ajustables y sus reglas de validacion (puro) |
| `sim.c` | Modelo del tanque para el modo SIM (puro) |
| `ui.c` | Teclas y pantallas del LCD (puro) |
| `cmd.c`, `line.c`, `fmt.c` | Comandos, armado de lineas, formato de texto (puros) |
| `hcsr04.c` | Driver del sensor con TIM3 |
| `pot.c` | Potenciometro con ADC1 por interrupcion |
| `servo.c` | Servo de la valvula con TIM2 |
| `keypad.c`, `lcd.c` | Drivers del teclado 4x4 y del LCD por I2C |
| `console.c`, `ringbuf.c` | UART con interrupciones y buffer circular |
| `tick.c`, `sched.c`, `tim_callbacks.c` | Base de tiempo, plazos sin deriva, reparto de callbacks |
| `rgb.c` | LED RGB |

## Compilar y cargar

1. Abrir STM32CubeIDE, `File > Open Projects from File System` y elegir la carpeta `ProyectoFinal`.
2. Compilar con el martillo (`Build`). Termina sin errores. El codigo propio compila sin advertencias con `-Wall -Wextra`;
   la libreria HAL de ST muestra 3 (`Banks` sin usar en `stm32f4xx_hal_flash`), que no se tocan.
3. Conectar la placa por USB y cargar con `Run`.
4. Abrir un terminal serie a 115200 8N1 en el puerto del ST-LINK.

`APP_DEBUG` (en `app_config.h`) activa lineas de depuracion que empiezan con `#` (`# KEY x`, `# POT n`,
`# LCD READY`). No forman parte del protocolo. En la entrega esta en 0.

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

- En el PC: `tests/test_core.c` prueba los modulos puros (formato, lineas, comandos, ajustes, control, pantallas y
  modelo del tanque). Ver `tests/README.md`.
- En la placa: las pruebas P1 a P5 de la propuesta, con sus datos en `docs/metricas/` y capturas en
  `docs/evidencias/`.

| Prueba | Estado | Resultado |
| --- | --- | --- |
| P1 medicion con regla a 5, 10, 15, 20 y 25 cm | Hecha | Error medio maximo de 0,56 cm |
| P2 la bomba enciende y apaga en los umbrales | Hecha | Histeresis correcta; un evento sin explicar (ver resultados) |
| P3 sensor tapado o sin eco | Hecha | SIN LECTURA en menos de 1 s, el sistema sigue activo y se recupera |
| P4 comandos validos e invalidos | Hecha | 26 de 26 comandos con la respuesta esperada |
| P5 modo simulacion con consumo variable | Hecha | Tres ciclos completos de la bomba y alarma critica con consumo alto |

Detalle y tablas en `docs/metricas/resultados_P1_P2_P3.md` y `docs/metricas/resultados_P4_P5.md`.

## Diferencias con la propuesta y limites conocidos

- **SIN LECTURA.** Cada medicion espera el eco como maximo 38 ms, como dice la propuesta. Pero la alarma se declara despues
  de 3 periodos seguidos sin eco valido (0,3 s), no al primer fallo, para que una sola lectura perdida no apague la
  bomba. El valor es `HC_MISS_LIMIT` en `app_config.h`; con 1 se declara en el primer periodo sin eco.
- **Telemetria y control.** El control decide cada 100 ms y la telemetria sale cada 1 s. Una linea puede mostrar un nivel
  que aun no cruzo el umbral aunque la bomba ya cambio (por ejemplo `LVL=79` con `PUMP=OFF`). El LCD se refresca antes.
- **Servo.** Necesita una fuente externa con la tierra comun y un capacitor (ver "Alimentacion del servo").
- **P2.** Quedo un encendido de la bomba con nivel 41 % sin explicar; esta documentado en `docs/metricas/`.
- **Ampliaciones opcionales** (display de 7 segmentos y matriz MAX7219): no se hicieron.

## Evidencias

- `docs/evidencias/aprobacion_profesor.png`: aprobacion del tema por el profesor.
- `docs/evidencias/b1_consola_comandos.png`: comandos validos e invalidos por UART (primera prueba).
- `docs/evidencias/b3_lcd_medicion.jpg`: LCD en modo REAL.
- `docs/evidencias/b3_lcd_valor_invalido.jpg`: LCD con `VALOR INVALIDO`.
- `docs/evidencias/b3_teclado_16_teclas.png`: las 16 teclas reconocidas por la UART.
- `docs/evidencias/b4_servo_cerrado.jpg`: modo REAL a 15,2 cm (nivel 59 %): bomba apagada, LED verde, servo cerrado.
- `docs/evidencias/b4_servo_abierto.jpg`: modo REAL a 25,7 cm (nivel 17 %): bomba encendida, LED azul, servo abierto.
- `docs/evidencias/demo.mp4`: video corto (1 minuto, sin audio): el LED y el servo siguen a la bomba, aparece `CRITICO` con consumo alto y la bomba se apaga al llegar a 80 %.
- `docs/metricas/`: registros de la terminal de las pruebas (P1 a P5, teclado, calibracion y servo en modo REAL) y sus resumenes.
