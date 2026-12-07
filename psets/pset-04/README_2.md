# Invasores

Juego de naves en la terminal, en C++17.

## Compilar

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/invasores
./build/simulacion
ctest --test-dir build --output-on-failure
```

Con sanitizers: `-DCON_SANITIZERS=ON` (ASan + UBSan) o `-DCON_TSAN=ON` (ThreadSanitizer).

## Como jugar

| Tecla | Accion |
|---|---|
| `a` / `A` | Izquierda |
| `d` / `D` | Derecha |
| espacio | Disparar (cadencia de 5 cuadros) |
| `r` / `R` | Otra partida (solo con la partida terminada) |
| `q` / `Q` | Salir |

Hay 3 oleadas. Los bunkers (`#`, `+`, `.`) se gastan con cada impacto.

## Mi extension: el Buzo (`V`)

- 2 vidas, 40 puntos.
- Nunca se mueve de lado: baja una fila cada 20 cuadros.
- Dispara cada 40 cuadros, cuando `(cuadro + columna inicial)` es multiplo de 40.
- Aparece en las oleadas 2 y 3.

Para agregarlo solo cambiaron `EnemigoBuzo` y la tabla de `registroEnemigos()` (ambas en `invasores.h`),
el unico lugar donde un caracter del nivel se convierte en un enemigo. `Juego` no cambio.