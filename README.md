# Bank CrownLedger

A console + GUI ATM / bank-management system written for a **Programming
Fundamentals** course. Built with parallel arrays and free functions (no
structs, classes, or STL containers), with all data persisted in plain text
files.

Two front-ends share one logic core:

| App | Description |
|-----|-------------|
| **AtmManager** | Console UI — the classic `<====>` terminal screens |
| **AtmRaylib** | [raylib](https://www.raylib.com/) GUI — ATM-style tile screens, mouse + keyboard, sound effects |

## Features

- Customer: withdraw, deposit, transfer, balance, mini-statement, PIN change
- Fast-cash presets, greeting + live clock, printable receipt export (GUI)
- Manager: open / close / activate / deactivate / search / list / unlock accounts
- 3-wrong-PIN lockout, encrypted PINs on disk, shared data across both apps

## Build

### Linux (quick)

```sh
./build.sh          # builds both apps
./build.sh run      # build + run the GUI
```

Requires `g++` and raylib. Install raylib on Ubuntu/Debian:
```sh
sudo apt install libraylib-dev        # or build from source
```

### Cross-platform (CMake)

Works on Linux, Windows, and macOS. If raylib isn't installed, CMake fetches
and builds it automatically.

```sh
cmake -B build
cmake --build build
./build/AtmManager      # console
./build/AtmRaylib       # gui
```

## Project layout

```
atm_logic.h / atm_logic.cpp   shared logic: accounts, transactions, file I/O
AtmManager.cpp                console front-end
AtmRaylib.cpp                 raylib GUI front-end
assets/fonts/                 Inter font (regular + bold)
assets/sfx/                   UI sounds (+ gen_sfx.py that generates them)
input.txt / trans.txt         seed data: accounts / transactions
Admin.txt                     encrypted manager PIN
Logic.md                      full design & logic documentation
AtmManager_original.cpp       the original single-file version (reference)
```

See [Logic.md](Logic.md) for the full design, data model, file formats, and
the list of bugs fixed from the original.

## Data files

The apps read/write `input.txt`, `trans.txt`, and `Admin.txt` in the working
directory. The committed copies are seed data — run from the project root (or
the CMake build dir, where they're copied automatically).

Default manager PIN: **4322**
