# Battleship

This repository is being developed in C11 as a local, browser-based Battleship
game. The code is organized by the project instructions; this phase establishes
the shared game types and board placement engine. AI, HTTP, rendering, and
combat behavior are not implemented yet.

## Build on Windows

Install MinGW-w64 GCC and run:

```bat
build.bat
```

The script compiles the required application source list and links Winsock2.
The server modules are currently scaffolding only, so the executable initializes
the core game state and exits.

## Run board tests on Windows

```bat
build_tests.bat
```

The tests cover board initialization, coordinate validation, ship lengths,
four-direction placement, edge placement, and invalid/overlapping placement
without board mutation. The test binary does not use or start the HTTP server.

## Current board API

`Board` contains a 10-by-10 array of `Cell` values. Each cell tracks a ship ID,
one-based section index, and hit/miss/untouched status. `board_can_place_ship`
validates a complete placement without changing state; `board_place_ship`
performs the write only after validation succeeds. Ships may touch, but may not
overlap or be placed more than once on one board.

`GameState` owns separate player and computer boards and ship arrays, so game
state is not kept in temporary board-initialization locals.
