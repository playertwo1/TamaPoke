# Simulador de PC de TamaPoke

Ejecuta el **sketch real** (las pestañas `.ino` unidas como hace arduino-cli, más los `.cpp` del proyecto)
en el PC, sin la placa: una ventana SDL2 de 480x480 muestra el `Arduino_Canvas` del juego (el de la
librería GFX Library for Arduino 1.6.9, compilada tal cual con un panel falso), el ratón hace de tactil
y la consola serie es stdin/stdout con los mismos comandos de `console.ino`.

| Pieza | En el simulador |
|---|---|
| Pantalla CO5300 por QSPI | panel falso; cada `gfx->flush()` actualiza la ventana |
| Tactil CST92xx | el ratón: clic = toque, arrastrar = deslizar, mantener = pulsacion larga (pasa por `handleTouch()`, el mismo camino que el chip) |
| Consola serie | stdin / stdout |
| NVS (`Preferences`) | archivo (`tamapoke_save.bin`): la partida persiste; `--reset` la borra |
| Tarjeta SD | `tools/sdcard` (solo lectura) + carpeta `sim-sd/` para lo que escribe el juego (granja...) |
| RTC | reloj del PC; `ADVANCE 2h` lo adelanta |
| Wi-Fi, HTTP, "Meet" (ESP-NOW), correo, audio, IMU, bateria/PMU | apagados (`stubs.cpp`, `shim/`) |

## Compilar

Windows, con MSYS2 UCRT64 (`C:\msys64\ucrt64`: gcc, cmake, ninja, SDL2, pkg-config, zlib, y Python 3 en el PATH):

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;$env:PATH"
cmake -S sim -B sim/build -G Ninja
cmake --build sim/build          # genera sim/build/tamapoke_sim.exe
```

Linux / WSL: igual, con `g++`, `cmake`, `ninja-build`, `libsdl2-dev`, `zlib1g-dev` y `python3`.

El primer build tarda unos minutos (`dex.h` y `regions.h` son enormes). `sim/gen_sketch.py` genera
`sim/build/sketch.cpp` a cada cambio de un `.ino`: `TamaPoke.ino` primero, el resto por orden alfabetico, con los
prototipos de las funciones puestos antes de la primera funcion (como arduino-cli; las que llevan valores por
defecto no se prototipan).

No hace falta tocar el juego: el simulador no modifica ningun archivo del sketch (ni `#ifdef TAMAPOKE_SIM`).

## Usar

```powershell
sim\build\tamapoke_sim.exe                      # ventana; escribe comandos en la terminal
sim\build\tamapoke_sim.exe --scale 2 --reset    # ventana doble y partida nueva
```

En la ventana: tecla **S** = captura, **P** = boton PWR, **Esc** = salir. La primera vez sale la eleccion del
inicial: toca uno (o escribe `DEMO`, abajo).

### Opciones

| Opcion | Efecto |
|---|---|
| `--scale N` | ventana de 480·N px |
| `--sd DIR` | la SD "de verdad" (solo lectura); por defecto `tools/sdcard` del repo |
| `--sdwrite DIR` | donde escribe el juego (por defecto `sim-sd/`, o `sim-sd-headless/` sin ventana, que se borra al empezar) |
| `--save FILE` | archivo de la NVS (con ventana: `tamapoke_save.bin`; sin ventana no se guarda salvo que se pida) |
| `--reset` | borra el save y la SD escrita |
| `--shots DIR` | carpeta de las capturas (por defecto `shots/`) |
| `--seed N` | semilla del azar (por defecto 1: las ejecuciones sin ventana son reproducibles) |
| `--headless` | sin ventana: ejecuta una lista de comandos y sale. Pide `--cmd "A;B;C"`, `--script FILE` o `--stdin` |

### Comandos

Los de `console.ino` van tal cual al juego (`WAKE`, `TAP x y`, `SWIPE`, `STATS`, `FARM`, `GYM r k`,
`GYMBATTLE r k`, `IDLE`, `IDLESIM h`, `IDLEREPORT`, `TEAM`, `LANG`, `PTS n`...). Mas los del simulador:

| Comando | Efecto |
|---|---|
| `WAIT ms` | deja correr el juego ms |
| `CLICK x y [ms]` | pulsa y suelta (por el camino del tactil) |
| `DRAG x1 y1 x2 y2 [ms]` | deslizar |
| `HOLD x y ms` | pulsacion larga (3 s sobre el bicho abre "recoger / soltar") |
| `SHOT [nombre]` | PNG 480x480 en `--shots` (igual que el `SHOT` de la placa, pero a archivo) |
| `FRAMES nombre` ... `FRAMES off` | guarda cada fotograma que dibuje el juego (p. ej. un replay) como `nombre-NNN.png` |
| `ADVANCE n[s\|m\|h\|d]` | adelanta el RTC (para probar la ruta de 2 en 2 h) |
| `ADVANCETO HH:MM` | adelanta el RTC hasta la proxima vez que sean esas HH:MM (7.15: la criacion y su limite por dia dependen del dia) |
| `DEMO` | deja una partida de ejemplo: Charmander nv. 25 y 4 mas en la granja (los gimnasios piden 2) |
| `BADGES r` | (consola del juego) las 8 medallas de la region r sin premio de lider, para probar la Copa |
| `SIMHELP`, `QUIT` | ayuda / salir |

Se ejecutan en orden: cada uno empieza cuando termino el anterior. En modo ventana tambien se pueden teclear
en la terminal mientras juegas.

### Recorrido de ejemplo (modo headless)

```powershell
sim\build\tamapoke_sim.exe --headless --script sim\scripts\tour.txt --shots sim\shots
```

Graba ~20 PNG: inicial, principal con el bicho, granja, gimnasio, batalla (inicio, 11 fotogramas del replay,
resultado), medalla, lista de gimnasios, ruta activada y el informe de la ruta. Copias en `docs/sim/`.

## Limites conocidos

- Las capturas se parecen a las de la placa pero no son identicas: la fuente y los colores salen del mismo
  `Arduino_Canvas`, sin el CO5300 por medio.
- Sin sonido, red, correo, "Meet", acelerometro ni bateria: esas pantallas se ven como en una placa sin radio.
- `DEMO` no fuerza el guardado: el nivel 25 se guarda cuando el juego guarda (tarda); lo que no es NVS
  de la granja si queda en `sim-sd/`.
- Cada `.cpp` del juego que usa hardware (`audio`, `link`, `mailbox`, `wifisync`, `phonesteps`, `rtcbat`,
  `backup`) esta sustituido por `sim/stubs.cpp` con "no hay"; si cambia una de sus cabeceras, el build avisa
  con un error de enlace.
- Las pruebas de la logica (`make -C test`) comparten `test/shim` con el simulador y siguen pasando.
- Librerias de terceros vendidas: `sim/third_party/README.md`.
