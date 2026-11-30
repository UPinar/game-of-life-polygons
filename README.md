# Game of Life Polygons

Conway's Game of Life in C with [raylib](https://www.raylib.com/).
You drop a filled polygon (a square, a pentagon, ... up to a near circle) in the middle
of the screen and watch it evolve. The live cells sit in a hash table, so the
board has no edges.

The same binary also runs without a window. It can measure how long a pattern takes
to settle, and it can search random symmetric "soups" for the ones that live longest.

<p>
  <img src="oscillators/osc2933.gif" alt="Seed 2933, period 8 oscillator" height="160">
  <img src="oscillators/osc3473.gif" alt="Seed 3473, period 10 oscillator" height="160">
  <img src="oscillators/osc9979.gif" alt="Seed 9979, period 5 oscillator" height="160">
</p>

## Build

You need a C compiler that accepts `-std=c2x` (a recent GCC or Clang) and raylib.
The Makefile targets Linux (X11).

```sh
# Debian / Ubuntu: raylib build dependencies
sudo apt install build-essential git cmake libx11-dev libxrandr-dev libxinerama-dev \
                 libxcursor-dev libxi-dev libgl1-mesa-dev

# raylib from source, installed to /usr/local
git clone --depth 1 https://github.com/raysan5/raylib.git
cmake -S raylib -B raylib/build -DCMAKE_BUILD_TYPE=Release
cmake --build raylib/build -j
sudo cmake --install raylib/build

# this project
make          # builds bin/game
make run      # builds and starts the window
make clean
```

## Window mode

```sh
./bin/game
```

The window opens borderless at 1920x1080 on the first monitor and hides the mouse
cursor. The board starts empty. Press a number key to drop a shape.

| Key | Action |
|---|---|
| `1` - `0` | Clear the board and drop a polygon (see the table below). Holding the key drops it again every frame. |
| `Space` | Pause / resume |
| `Down` | Slower: doubles the frames per generation, up to 64 (about one generation a second) |
| `Up` | Faster: halves the frames per generation, down to 1 (one generation per frame, 60 per second) |
| Mouse wheel, `-`, `=` | Zoom out / in |
| `Esc` | Quit |

| Key | Shape |
|---|---|
| `1` | 4 sides, turned 45 degrees (a diamond) |
| `2` | 5 sides |
| `3` | 6 sides |
| `4` | 8 sides |
| `5` | 10 sides |
| `6` | 12 sides |
| `7` | 15 sides |
| `8` | 20 sides |
| `9` | 36 sides |
| `0` | 120 sides (close to a circle) |

Every polygon is 121 cells across and always lands on the same center cell.
Once the live cell count changes by 50 or fewer for 10 generations in a row, the
same polygon drops again on top of what is left. The board keeps going until
you press another key.

Every 30 generations the terminal prints whether the pattern still looks the same
after a left-right mirror, an up-down mirror and a 90 degree turn:

```
gen 30: cells 3544, mirror-LR yes, mirror-UD yes, rot90 yes
```

### Replay a soup from a search

```sh
./bin/game --seed <seed> <half>
```

This opens the window with the symmetric soup of that seed (see `--search` below)
instead of an empty board. When the soup repeats an earlier state, the same soup
drops again. Pressing a number key switches back to the polygons.

```sh
./bin/game --seed 2933 16
```

## Headless modes

These print to the terminal and open no window.

### `--headless <key> <generations>`

Runs the polygon of one number key (`0`-`9`) for the given number of generations.
It prints the symmetry line every 30 generations. Then it runs the polygon again
from the start and reports when it settled.

```sh
./bin/game --headless 1 300
...
life: settled at gen 151, period 2, 368 cells
```

"Settled" means a state came back. Period 1 is a still life, 2 or more is an
oscillator. Repeats longer than 600 generations are not looked for. A pattern
that sends gliders away never repeats, so it ends as
`no repeat within the limit`.

### `--search <soups> <half> <max generations>`

Builds random soups for the seeds `1` to `<soups>`. Each soup is a
`(2*half+1)` x `(2*half+1)` square, half filled. It is copied across all 8
mirrors and turns of the square, so it starts fully symmetric. Each soup runs
until it repeats or hits the generation limit. At the end the search prints
the ten soups that took longest to settle.

```sh
./bin/game --search 10000 16 5000
...
10000 soups, size 33 x 33: 543 died out, 232 no repeat, 0 symmetry breaks
longest to settle:
  seed 5310: settled at gen 1366, period 2, 872 cells
  ...
```

`symmetry breaks` counts soups that lost their symmetry. The Game of Life rules
are themselves symmetric, so this number should stay 0.

## Results

Out of 10,000 soups (`--search 10000 16 5000`), only 8 settled into an oscillator with a
period of 5 or more. Replay any of them with `./bin/game --seed <seed> 16`.

| Seed | 1899 | 3473 | 3804 | 2933 | 7707 | 8710 | 9982 | 9979 |
|---|---|---|---|---|---|---|---|---|
| Period | 10 | 10 | 10 | 8 | 8 | 8 | 8 | 5 |

<p>
  <img src="oscillators/osc1899.gif" alt="Seed 1899, period 10" title="seed 1899, period 10" height="140">
  <img src="oscillators/osc3473.gif" alt="Seed 3473, period 10" title="seed 3473, period 10" height="140">
  <img src="oscillators/osc3804.gif" alt="Seed 3804, period 10" title="seed 3804, period 10" height="140">
  <img src="oscillators/osc2933.gif" alt="Seed 2933, period 8" title="seed 2933, period 8" height="140">
  <img src="oscillators/osc7707.gif" alt="Seed 7707, period 8" title="seed 7707, period 8" height="140">
  <img src="oscillators/osc8710.gif" alt="Seed 8710, period 8" title="seed 8710, period 8" height="140">
  <img src="oscillators/osc9982.gif" alt="Seed 9982, period 8" title="seed 9982, period 8" height="140">
  <img src="oscillators/osc9979.gif" alt="Seed 9979, period 5" title="seed 9979, period 5" height="140">
</p>

## License

[MIT](LICENSE)
