# Pruebas en el PC

`test_core.c` prueba los modulos puros (sin HAL): `fmt`, `line`, `cmd`, `settings` y `control`.
Cubre el armado de lineas, el nivel, la bomba con histeresis, las alarmas, la mediana, los comandos validos e invalidos, las reglas de rango de los
parametros y el formato de la linea de estado.

Desde la raiz del repositorio (necesita `gcc`):

```
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -I ProyectoFinal/Core/Inc tests/test_core.c ProyectoFinal/Core/Src/app/cmd.c ProyectoFinal/Core/Src/app/control.c ProyectoFinal/Core/Src/app/fmt.c ProyectoFinal/Core/Src/app/line.c ProyectoFinal/Core/Src/app/settings.c -o test_core
./test_core
```

Resultado esperado: `RESULTADO: todo bien (0 fallas)`.
