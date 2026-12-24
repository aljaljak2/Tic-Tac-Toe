# Tic-Tac-Toe backend

A backend for a two-player 3x3 Tic-Tac-Toe game, written in C++20 with Qt 6. The game logic is a
library with no user interface. Two small programs demonstrate it: a terminal application with all
features, and a simple window for a quick game.

## Requirements

- A C++20 compiler (GCC, Clang, MinGW or Visual Studio 2022)
- Qt 6.4 or newer (Qt Core, Qt Widgets and Qt Test are used)
- CMake 3.21 or newer, and Ninja

**Linux (Ubuntu/Debian)**

```bash
sudo apt install g++ cmake ninja-build qt6-base-dev
```

**macOS** (with [Homebrew](https://brew.sh))

```bash
xcode-select --install
brew install cmake ninja qt
```

**Windows**

1. Run the [Qt installer](https://www.qt.io/download-qt-installer) (it needs a free Qt account),
   choose a custom installation and select:
   - under Qt 6: *MinGW 64-bit*
   - under Tools: *MinGW 64-bit*, *CMake* and *Ninja*
2. Open "Qt 6 (MinGW 64-bit)" from the Start menu. It is a command prompt that already knows where
   Qt and the compiler are. Add CMake and Ninja to it:

```bat
set PATH=C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;%PATH%
```

Visual Studio 2022 with Qt for MSVC should also work. Another option is WSL with Ubuntu, using the
Linux instructions.

## Build and test

Run these commands in the project folder. They are the same on every system.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

If CMake cannot find Qt, add `-DCMAKE_PREFIX_PATH=<path to Qt>` to the first command. With Homebrew,
the path is the output of `brew --prefix qt`.

You can also open `CMakeLists.txt` in Qt Creator and build from there. To play, turn on "Run in
terminal" in the run settings of the project.

## Run

**Use the terminal application for the full demo.** It supports several games, move history, scripted
demos and every kind of invalid move. The window is only for a quick look: it plays one game at a
time, and the players switch automatically.

| | Linux and macOS | Windows |
|---|---|---|
| Play | `./build/src/console/ttt_console` | `build\src\console\ttt_console.exe` |
| Run a demo | `./build/src/console/ttt_console demo/win_game.txt` | `build\src\console\ttt_console.exe demo\win_game.txt` |
| Play in a window | `./build/src/gui/ttt_gui` | `build\src\gui\ttt_gui.exe` |

`demo/invalid_moves.txt` shows every kind of invalid move and two games side by side.

| Command | Meaning |
|---|---|
| `new` | Start a new game and select it |
| `move X 0 2` | Play X in row 0, column 2 (both go from 0 to 2) |
| `show`, `history` | Show the board, or the moves so far |
| `list`, `use 1` | Show all games, or switch to game 1 |
| `help`, `quit` | Show the commands, or leave |

## Log files

Every run writes a new log file to `logs/` in the current folder and prints its path at the start.
Use `--log-file <path>` to choose another file. Each line is one event:

```
2026-12-23T14:32:10.123Z WARN ttt.game thread=4711 event=move_rejected game=<id> player=O row=1 col=1 reason=cell_occupied
```

To investigate a problem, find the rejected moves, then follow that game by its ID:

```bash
grep move_rejected logs/*.log
grep "game=<id>" logs/*.log
```

The accepted moves can be typed into the console again to repeat the same game. On Windows, use
`findstr` instead of `grep`.

## Design

```
src/core/      the library: all rules and game state
src/console/   the terminal application: reads commands and prints results
src/gui/       the window: turns clicks into moves
tests/         automated tests
demo/          scripted games, also run as tests
```

- **`Board`** stores the marks. **`Game`** adds the rules: turns, valid moves, wins and draws.
  **`GameManager`** runs many games and finds them by ID.
- **Win detection takes constant time.** `Game` keeps one counter for each row, column and diagonal.
  X adds 1 and O subtracts 1, so a counter at +3 or -3 is a win. The cost is extra state that must
  stay in sync with the board, so both change only in `Game::makeMove`.
- **Invalid moves are normal input, not errors.** `makeMove` returns a `MoveResult` with the reason
  instead of throwing an exception. A rejected move changes nothing.
- **The core classes are plain C++, not `QObject`s.** They need no signals, and games stay easy to
  copy and test.
- **Only `GameManager` logs moves.** `Game` does not know its own ID and stays free of logging. A move
  is logged while its game is locked, so the log has the moves in the order they were played.

### Multiple games at the same time

`GameManager` can be used from any thread. One lock protects the list of games, and each game has its
own lock, so games do not block each other while a move is checked and played. They share only the
log file, which is locked while a line is written. Callers get a copy of the game state, never a
reference to a game that another thread may change.

## Tests

- All 8 winning lines for both players, a draw, and a win on the ninth move
- Every kind of invalid move, checking that the game did not change
- Unknown and removed games, and games that must not affect each other
- 8 threads competing for the same cell, and 8 threads playing 100 games each
- The content of the log, and that it reaches the file

With GCC or Clang on Linux or macOS, the tests can also run with ThreadSanitizer, which reports data
races:

```bash
cmake -S . -B build-tsan -G Ninja -DTTT_SANITIZE_THREAD=ON
cmake --build build-tsan
ctest --test-dir build-tsan --output-on-failure
```

## Possible next steps

These were left out to keep to the scope of the task:

- a network API, so that players can use different computers
- saving games to a database
- a computer opponent, as another user of `GameManager`

