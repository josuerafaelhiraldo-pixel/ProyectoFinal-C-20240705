# Resultados de las pruebas P4 y P5, y de la interfaz (LCD y teclado)

Datos crudos en esta misma carpeta (registros de la terminal, sin editar). Las pruebas P1, P2 y P3 estan en
`resultados_P1_P2_P3.md`.

| Archivo | Contenido |
| --- | --- |
| `p4_comandos.txt` | P4: 26 comandos validos e invalidos con sus respuestas, escritos con eco local. |
| `sim_primera_prueba.txt` | Modo SIM: potenciometro de un extremo al otro, bomba, alarma critica y regreso a REAL. |
| `p5_sim_consumo_variable.txt` | P5: tres ciclos completos de la bomba en modo SIM con consumo constante, `STATUS` y `MODE REAL`. |
| `b3_calibracion_teclado.txt` | Calibracion por teclado: valida, invalida, cancelada y restaurada. |
| `b3_umbrales_teclado.txt` | Umbrales por teclado: validos, invalidos, cancelados y restaurados. |
| `b3_umbrales_bomba.txt` | Los umbrales fijados por teclado cambian el estado de la bomba. |

Los registros de modo SIM incluyen lineas `# POT n` (lectura del potenciometro de 12 bits, de 0 a 4095) y los de
teclado lineas `# KEY x`. Son mensajes de depuracion que empiezan con `#` y no forman parte del protocolo.

## P4: comandos validos e invalidos

Archivo `p4_comandos.txt`. Valores iniciales: vacio 30 cm, lleno 5 cm, LOW 30, HIGH 80. Distancia medida: 17,9 cm.

| # | Comando | Respuesta | Correcta |
| --- | --- | --- | --- |
| 1 | `STATUS` | linea de estado y `OK` | si |
| 2 | `MODE SIM` | `OK` | si |
| 3 | `MODE REAL` | `OK` | si |
| 4 | `LOW 25` | `OK` | si |
| 5 | `HIGH 90` | `OK` | si |
| 6 | `EMPTY 40` | `OK` | si |
| 7 | `FULL 8` | `OK` | si |
| 8 | `STATUS` | linea de estado y `OK` | si |
| 9 | `LOW 5` | `ERR 2` | si (menor que 10) |
| 10 | `LOW 95` | `ERR 2` | si (no es menor que HIGH) |
| 11 | `HIGH 96` | `ERR 2` | si (mayor que 95) |
| 12 | `HIGH 20` | `ERR 2` | si (no es mayor que LOW) |
| 13 | `EMPTY 5` | `ERR 2` | si (menor que 10) |
| 14 | `EMPTY 250` | `ERR 2` | si (mayor que 200) |
| 15 | `FULL 1` | `ERR 2` | si (menor que 2) |
| 16 | `FULL 40` | `ERR 2` | si (no es menor que EMPTY) |
| 17 | `LOW abc` | `ERR 2` | si |
| 18 | `LOW` | `ERR 2` | si |
| 19 | `MODE XYZ` | `ERR 2` | si |
| 20 | `HOLA` | `ERR 1` | si |
| 21 | 40 letras `A` | `ERR 1` | si (linea de mas de 32 caracteres) |
| 22 | `EMPTY 30` | `OK` | si |
| 23 | `FULL 5` | `OK` | si |
| 24 | `HIGH 80` | `OK` | si |
| 25 | `LOW 30` | `OK` | si |
| 26 | `STATUS` | linea de estado y `OK` | si |

- Los 26 comandos dieron la respuesta esperada. Un comando invalido no cambio ningun valor ni detuvo la telemetria
  (una linea por segundo durante toda la prueba).
- Los cambios de calibracion se ven en el nivel con la distancia fija en 17,9 cm:

| Calibracion (vacio / lleno) | `LVL` medido | `(vacio - d) / (vacio - lleno)` |
| --- | --- | --- |
| 30 / 5 | 48 | 48,4 |
| 40 / 5 | 63 | 63,1 |
| 40 / 8 | 69 | 69,1 |
| 30 / 8 | 55 | 55,0 |
| 30 / 5 (restaurada) | 48 | 48,4 |

- `MODE SIM` y `MODE REAL` cambian el origen de los datos al instante: en SIM el nivel arranca en 50 % y al volver
  a REAL se retoma la lectura del sensor.
- La distancia salta de vez en cuando de 17,9 a 18,2 o 19,2 cm en una sola linea (por ejemplo `t` = 41000, 58000,
  66000 y 91000 ms). Es el eco del sensor rebotando en otra superficie cercana; no cambio ninguna decision del
  control.

## P5: modo simulacion con consumo variable

En modo SIM el nivel lo calcula el programa: con la bomba encendida entra un caudal fijo de 4 % del tanque por
segundo, y el consumo va de 0 a 8 % por segundo segun el potenciometro. El nivel arranca en 50 %. La distancia que
se informa es la que mediria el sensor con ese nivel y la calibracion actual.

### Consumo variable (`sim_primera_prueba.txt`)

El potenciometro se llevo de un extremo al otro. Sus lecturas fueron de unas 65 a 73 (consumo minimo) y de unas
4010 a 4014 (consumo maximo).

| `t` (ms) | `# POT` | Que ocurre |
| --- | --- | --- |
| 3000 - 6000 | 465 | `LVL` baja 1 punto por segundo (0,9 % por segundo esperado), 50 a 47 |
| 8000 - 10000 | 68 - 73 | `LVL` casi no baja: 46 |
| 12000 - 16000 | 883 - 2527 | el consumo crece y `LVL` baja cada vez mas rapido: 45 a 32 |
| 17000 | 2938 | `LVL` 29: la bomba pasa a ON |
| 19000 - 22000 | 4010 - 4014 | consumo maximo: `LVL` baja 4 puntos por segundo con la bomba en ON (8 menos 4 de entrada) |
| 23000 | 4011 | `LVL` 8: `ALM=1` (nivel critico) |
| 26000 - 28000 | 3045 - 2066 | `LVL` 0, se queda en el piso |
| 30000 - 33000 | 1024 - 72 | el consumo cae y `LVL` sube: 2, 4, 6 y 10 |
| 33000 | 72 | `LVL` 10: `ALM=0` |
| 34000 - 46000 | 66 - 73 | consumo minimo: `LVL` sube 4 puntos por segundo (la entrada) hasta 61 |
| 46000 | - | comando `MODE REAL`: vuelve la lectura del sensor |

### Ciclos de la bomba (`p5_sim_consumo_variable.txt`)

Con el potenciometro entre 1000 y 1060 casi todo el tiempo (consumo de unos 2 % por segundo):

| `t` (ms) | Cambio de la bomba | `LVL` en esa linea |
| --- | --- | --- |
| 30000 | OFF a ON | 30 |
| 56000 | ON a OFF | 79 (el cruce de 80 ocurrio dentro del segundo) |
| 81000 | OFF a ON | 31 |
| 105000 | ON a OFF | 80 |
| 162000 | OFF a ON | 32 |
| 186000 | ON a OFF | 80 |

- Tres encendidos y tres apagados: tres ciclos completos de histeresis.
- Con la bomba en ON y el potenciometro en 1040 a 1050, `LVL` sube 2 puntos por segundo (4 de entrada menos 2 de
  consumo): de 45 en `t` = 38000 a 79 en `t` = 55000. Con la bomba en OFF baja 2 puntos por segundo: de 77 en
  `t` = 57000 a 31 en `t` = 80000. Es lo esperado.
- La bomba cambia a `LVL` 30 y 80, pero la linea muestra 31 o 79 porque el control decide cada 100 ms y la
  telemetria sale una vez por segundo: en esa fraccion de segundo el nivel ya se movio 0,2 puntos por paso.
- El comando `STATUS` (`t` = 184075 ms) responde la linea de estado y `OK` en modo SIM, y `MODE REAL` devuelve la
  lectura del sensor.

## Interfaz: LCD 16x2 y teclado 4x4

| Prueba | Resultado | Archivo |
| --- | --- | --- |
| LCD por I2C, direccion 0x27 | `N:92% D:7.0cm` y `B:OFF R`, igual que la telemetria (`LVL=92`, `DIST=7.0`) | `docs/evidencias/b3_lcd_medicion.jpg` |
| Teclado: las 16 teclas | Cada una se reconoce una sola vez y en orden, sin rebotes | `docs/evidencias/b3_teclado_16_teclas.png` |
| Calibracion por teclado (`B`) | Con 25 / 4, `LVL` pasa de 80 a 71 (`(25 - 10) / (25 - 4)` = 71,4); con lleno mayor o igual que vacio no cambia nada; cancelar con `*` no cambia nada; restaurar da 80 | `b3_calibracion_teclado.txt` |
| Umbrales por teclado (`C`) | Validos, bajo mayor que alto y alto mayor que 95 rechazados con `VALOR INVALIDO`, cancelar, `LOW 25` por UART y restaurar a 30 / 80 | `b3_umbrales_teclado.txt`, `docs/evidencias/b3_lcd_valor_invalido.jpg` |
| Los umbrales gobiernan la bomba | Con LOW 85 y HIGH 90 y nivel 80 %, `PUMP` pasa a ON en la linea siguiente; al restaurar 30 / 80 vuelve a OFF | `b3_umbrales_bomba.txt` |

- Las teclas `A`, `B`, `C` y `D` no hacen nada mientras se edita un valor, y los digitos se limitan a 3.
- La telemetria siguio saliendo cada segundo sin interrupcion mientras se atendian el teclado y el LCD.
- Una de las pistas de la fila 3 del teclado de membrana (teclas `7`, `8`, `9` y `C`) se danio y se reparo; despues se
  comprobo con los registros de umbrales y de calibracion.

## LED RGB y valvula (servo)

El LED RGB (verde en reposo, azul con la bomba encendida, rojo con cualquier alarma) se comprobo en modo REAL:

| Situacion | Color |
| --- | --- |
| Sensor tapado (`ALM=3`) | rojo |
| Carton a 25 - 26 cm (bomba en ON) | azul |
| Carton a unos 10 cm y a 20 cm (bomba en OFF) | verde |

La valvula es un servo de 9 g en PA5 (D13) con PWM de 20 ms: 1000 us con la bomba apagada (cerrada) y 2000 us con
la bomba encendida (abierta). En modo SIM, el servo cambia de posicion justo en los cambios de la bomba.

Alimentacion: el servo arranca con tirones continuos y no se mueve si se alimenta con el 5 V de una placa Arduino
usada como fuente (el voltaje cae cuando pide corriente y el servo se reinicia una y otra vez). Con una fuente
externa de 6,36 V en vacio y un capacitor de 470 uF en paralelo gira con fuerza y sin tirones. El servo no se
calienta. La tierra de la fuente esta unida a la de la placa.
