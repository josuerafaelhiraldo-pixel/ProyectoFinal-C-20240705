# Resultados de las pruebas P1, P2 y P3 (modo REAL)

Datos crudos en esta misma carpeta (registros de la terminal, sin editar):

| Archivo | Contenido |
| --- | --- |
| `p1_p2_registro.txt` | Recorrido con la regla a 5, 10, 15, 20 y 25 cm, y de regreso a 20, 15 y 10 cm. Las lineas `OK` son separadores entre bloques (comando `MODE REAL`, que no cambia nada). |
| `p2_retencion_on_20cm.txt` | 274 s con el carton quieto a 20 cm y la bomba en ON (conserva su estado). |
| `p2_20cm_estable.txt` | Reinicio de la placa y 60 s con el carton quieto a 20 cm: la bomba arranca y sigue en OFF. |
| `p3_sin_eco.txt` | Sensor tapado y destapado: SIN LECTURA y recuperacion. |

Montaje: HC-SR04 fijo, un carton plano que se acerca o se aleja, distancia medida con regla desde la cara del
sensor. Valores por defecto: vacio 30 cm, lleno 5 cm, bomba ON con nivel <= 30 %, OFF con nivel >= 80 %.
En `p1_p2_registro.txt` la telemetria llega cada 1000 ms exactos en sus 860 lineas.

## P1: precision de la medicion

Para cada distancia se tomo la ventana en la que el carton estaba quieto (ver instante `t` de la telemetria) y se
descartaron las lecturas a mas de 1,5 cm de la mediana de la ventana (movimiento del carton al colocarlo).

| Regla (cm) | Ventana `t` (ms) | Lecturas | Descartadas | Media (cm) | Mediana (cm) | Min - Max | Error medio (cm) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 5 | 301000 - 370000 | 70 | 0 | 4,93 | 5,00 | 4,7 - 5,0 | -0,07 |
| 10 | 375000 - 429000 | 55 | 0 | 9,93 | 10,00 | 9,7 - 10,4 | -0,07 |
| 15 | 466000 - 512000 | 47 | 0 | 14,96 | 14,90 | 14,9 - 16,2 | -0,04 |
| 20 | 619000 - 681000 | 63 | 0 | 20,56 | 20,40 | 20,4 - 21,8 | +0,56 |
| 25 | 700000 - 795000 | 96 | 2 | 25,53 | 25,50 | 25,0 - 26,8 | +0,53 |
| 20 (regreso) | 797000 - 850000 | 54 | 5 | 20,00 | 20,10 | 19,4 - 20,1 | +0,00 |
| 15 (regreso) | 926000 - 981000 | 56 | 0 | 14,97 | 14,90 | 14,8 - 15,9 | -0,03 |
| 10 (regreso) | 997000 - 1069000 | 73 | 0 | 10,26 | 10,30 | 9,3 - 11,0 | +0,26 |

- Error medio maximo en valor absoluto: **0,56 cm** (2,2 % a 25 cm). De 5 a 15 cm es de 0,07 cm o menos.
- Las lecturas se agrupan en escalones de 0,3 a 0,4 cm (por ejemplo 9,7 / 10,0 / 10,3 / 10,4): es la resolucion
  del propio sensor, no del programa. El programa calcula la distancia con una resolucion de 0,1 cm.
- La incertidumbre de la regla y de la alineacion del carton (algunos milimetros) es del mismo orden que el error.

## P2: la bomba enciende y apaga en los umbrales

Todas las transiciones de `p1_p2_registro.txt`:

| `t` (ms) | Cambio | Distancia | Nivel | Correcto |
| --- | --- | --- | --- | --- |
| 852000 | ON -> OFF | 9,3 cm | 83 % | si (>= 80 %) |
| 860000 | OFF -> ON | 40,3 cm | 0 % | si (<= 30 %); lectura aislada de 40,3 cm |
| 869000 | ON -> OFF | 7,3 cm | 91 % | si |
| 876000 | OFF -> ON | 25,7 cm | 17 % | si |
| 987000 | ON -> OFF | 8,6 cm | 86 % | si |
| 527000 | OFF -> ON | 19,8 cm | 41 % | **no explicado** (ver abajo) |

- Histeresis: entre 30 % y 80 % la bomba conserva su estado. Con ON se mantuvo en 40 %, 60 % y 54 %
  (`p1_p2_registro.txt` y `p2_retencion_on_20cm.txt`, 274 s seguidos en ON a 20 cm); con OFF se mantuvo en 36 %,
  41 % y 44 %, y 60 s seguidos a 20 cm tras reiniciar (`p2_20cm_estable.txt`).
- Niveles: las 860 lineas de `p1_p2_registro.txt` cumplen `(30 - d) / 25` redondeado (diferencia maxima de 1 %).
- Alarmas: las 860 lineas coinciden con la regla, incluidos los bordes: nivel 96 % da ALM=2 y 95 % da ALM=0; nivel
  8 % da ALM=1 y 10 % da ALM=0.

**Evento no explicado.** En `t=527000` la bomba paso a ON con nivel 41 %, cuando solo debe encenderse con 30 % o
menos. La telemetria es de una linea por segundo y no se ve lo que paso en ese segundo; en ese tramo se estaba
colocando el carton a 20 cm (hay lecturas sueltas de 21,1 y 17,5 cm alrededor), por lo que lo mas probable es que
el carton se moviera unas decimas de segundo. No se pudo reproducir: despues se midieron 274 s (bomba en ON) y 60 s
tras reiniciar (bomba en OFF) con el carton quieto a 20 cm, sin ningun cambio.

## P3: sensor tapado (sin eco)

`p3_sin_eco.txt`, con el carton a unos 27 cm (nivel 12 %, bomba ON):

| `t` (ms) | Situacion | DIST | LVL | PUMP | ALM |
| --- | --- | --- | --- | --- | --- |
| 804000 - 808000 | carton a 27 cm | 26,8 - 27,7 | 9 - 13 | ON | 0 (una linea con 1: nivel 9 %) |
| 809000 | se tapa el sensor | `---` | 0 | OFF | 3 |
| 813752 | comando `STATUS` con el sensor tapado | `---` | 0 | OFF | 3, y responde `OK` |
| 809000 - 825000 | sensor tapado (17 s) | `---` | 0 | OFF | 3 |
| 826000 - 836000 | se retira lo que tapaba (lecturas inestables) | 19,6 - 57,3 o `---` | 0 - 42 | ON u OFF | 0, 1 o 3 |
| 837000 - 852000 | sensor libre, carton a 27 cm | 26,8 - 26,9 | 12 - 13 | ON | 0 |

- Sin eco, el sistema marca SIN LECTURA en menos de un segundo (tres periodos de 100 ms seguidos sin eco valido),
  apaga la bomba y sigue atendiendo comandos.
- Al destapar vuelve a medir solo, sin reiniciar. Entre 826000 y 836000 las lecturas fluctuan porque el sensor
  estaba parcialmente cubierto o se estaba retirando el pano.
