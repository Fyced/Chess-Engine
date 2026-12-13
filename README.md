# Chess Engine & Position Analyzer

Motor de ajedrez escrito desde cero en C++20, con interfaz gráfica en Qt 6 y compatible con el protocolo UCI.

Mi objetivo con este proyecto es entender e implementar por mí mismo los algoritmos de búsqueda que usan los motores de ajedrez: Negamax, poda alpha-beta y las optimizaciones que vienen después. No uso ningún motor existente; Stockfish solo me sirve como referencia para comparar.

## Características

- **Reglas completas**: todos los movimientos legales, incluidos enroque, captura al paso y promoción; jaque, jaque mate, ahogado, triple repetición, regla de los 50 movimientos y material insuficiente.
- **Búsqueda Negamax con poda alpha-beta**, con detección de mates (preferencia por el mate más rápido) y de repeticiones.
- **Evaluación incremental**: material y tablas de posición por pieza (*piece-square tables*), actualizadas en cada jugada sin recorrer el tablero.
- **Zobrist hashing** para identificar posiciones en tiempo constante.
- **Contempt**: penalización de las tablas por repetición para que el motor no busque empatar cuando no le conviene.
- **Interfaz gráfica** con arrastrar y soltar, resaltado de jugadas legales, historial en notación algebraica, carga y copia de FEN y partidas contra el motor con cualquier color.
- **Protocolo UCI**, para usar el motor en otras interfaces (Cute Chess, Arena, En Croissant) y enfrentarlo a otros motores.

## Estructura

```
ChessEngine/
├── include/
│   ├── engine/
│   │   ├── Types.h        Tipos básicos, valores de las piezas y tablas de posición
│   │   ├── Board.h        Estado de la posición, FEN, hacer y deshacer jugadas
│   │   ├── MoveGen.h      Generación de movimientos legales
│   │   ├── Game.h         Partida completa: historial, notación y fin de partida
│   │   ├── Search.h       Búsqueda de la mejor jugada
│   │   └── Zobrist.h      Hashing de posiciones
│   └── gui/               Ventana principal y widget del tablero (Qt)
├── src/
│   ├── engine/            Implementación del motor
│   ├── gui/               Implementación de la interfaz
│   ├── uci/main.cpp       Ejecutable UCI
│   └── main.cpp           Partida en consola
└── tests/
    └── perft_tests.cpp    Validación del generador y del estado incremental
```

El motor se compila como una librería independiente (`engine`) que comparten la interfaz gráfica, el ejecutable UCI y los tests. La interfaz no sabe cómo funciona el motor por dentro: solo le pide la mejor jugada.

## Cómo funciona

**Representación.** El tablero es un array de 64 casillas. Además de las piezas, la posición guarda el turno, los derechos de enroque, la casilla de captura al paso y los contadores de jugadas. Para deshacer una jugada, cada `makeMove` guarda en una pila lo que no se puede deducir de la propia jugada (pieza capturada, derechos de enroque, etc.).

**Generación de movimientos.** Primero genero las jugadas pseudo-legales de cada pieza y después descarto las que dejan al rey en jaque. Lo he validado con **perft**, que cuenta todas las posiciones alcanzables a una profundidad dada y las compara con valores de referencia conocidos.

**Búsqueda.** Uso Negamax, una formulación de Minimax para juegos de suma cero que evalúa siempre desde el punto de vista del bando que mueve. La poda alpha-beta descarta las ramas que no pueden cambiar el resultado; en mis pruebas reduce el número de nodos explorados entre 10 y 100 veces sin cambiar la jugada elegida.

**Evaluación.** Suma el material (peón 100, caballo 320, alfil 330, torre 500, dama 900) y el valor de posición de cada pieza según su casilla. Las dos cosas se actualizan de forma incremental en `makeMove`, así que evaluar una posición es inmediato.

## Compilación

Necesitas un compilador con C++20, CMake 3.20 o superior y, para la interfaz gráfica, Qt 6. En Windows, con MSYS2 (terminal UCRT64):

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base
```

Después, desde la carpeta del proyecto:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Si CMake no encuentra Qt 6, compila igualmente el resto de ejecutables y se salta la interfaz gráfica.

| Ejecutable | Descripción |
|---|---|
| `chess_gui` | Interfaz gráfica |
| `chess_uci` | Motor en modo UCI |
| `chess` | Partida en consola (jugadas en formato `e2e4`) |
| `perft_tests` | Tests de validación |

## Tests

`perft_tests` comprueba el generador de movimientos en seis posiciones de referencia, entre ellas la posición inicial (hasta profundidad 5) y *Kiwipete* (hasta profundidad 4), una posición diseñada para incluir enroques, capturas al paso y promociones. Todos los valores coinciden con los publicados.

Además, recorre el árbol de jugadas de esas posiciones y comprueba en cada nodo que el material, la puntuación posicional y el hash calculados de forma incremental coinciden con los calculados desde cero.

## Pruebas de fuerza

Mido cada mejora enfrentando la versión nueva a la anterior con `cutechess-cli`, usando un libro de aperturas para que cada partida empiece desde una posición distinta y cada apertura se juegue con ambos colores.

| Enfrentamiento | Partidas | Resultado | Diferencia estimada |
|---|---|---|---|
| v2 (alpha-beta, tablas de posición, contempt) contra v1.2 | 30 | +28 −1 =1 | ≈ +500 Elo |

## Próximos pasos

- [ ] Ordenación de jugadas (capturas primero, MVV-LVA)
- [ ] Quiescence search, para eliminar el efecto horizonte
- [ ] Iterative deepening y gestión del tiempo
- [ ] Tabla de transposición
- [ ] Evaluación por fases, peones pasados y seguridad del rey
- [ ] Bitboards
- [ ] Bot en Lichess

## Tecnologías

C++20 · Qt 6 · CMake · Git
