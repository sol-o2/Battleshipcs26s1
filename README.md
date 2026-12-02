# Battleship

Battleship is a single-player C11 game served from a local Windows HTTP server.
The browser interface, CSS, and placement interaction script are all generated
by C. No separate HTML, CSS, or JavaScript source files or external assets are
required.

## Build and run on Windows

Install MinGW-w64 GCC and ensure `gcc` is available on `PATH`. Open Command
Prompt in this repository and run:

```bat
build.bat
battleship.exe
```

Keep the command window open, then visit <http://127.0.0.1:8080>. The server
listens on the loopback interface only. Press Ctrl+C in the command window to
stop it. If port 8080 is already in use, stop the other local service before
starting Battleship.

Run the independent logic, AI, HTTP parsing/routing, and rendering tests with:

```bat
build_tests.bat
```

## Game flow

1. Choose a seed (`0` selects one from system time) and difficulty, then start.
2. Deploy each ship by dragging a fleet card onto a board cell or selecting a
   ship and clicking a cell. Use arrow keys or W/A/S/D to set its heading.
   The standard coordinate form remains available as a fallback. Ships may
   touch but cannot overlap.
3. Select an unshot hostile-grid cell to fire. The computer responds once.
4. Restart from the result screen to configure another game.

Placement interactions and asynchronous form updates are generated in C and
served from `/app.js`; no standalone JavaScript source is maintained. Placement,
shots, and restart actions update the current screen in place, while standard
HTML POST/Redirect/GET behavior remains as a fallback if JavaScript is disabled.
Shot markers use distinct impact and splash styles for incoming and outgoing
fire. The combat timer advances locally from the server-provided start time, so
it does not refresh or poll the page.

## Module map

- `include/battleship.h`: shared constants, enums, cells, boards, ships, and
  per-game state.
- `board.c`: board setup, coordinate and placement validation, shots, and
  sinking/remaining-fleet helpers.
- `game.c`: seeded game startup, bounded computer fleet placement, player
  deployment, turns, combat, and game results.
- `ai.c`: five target-selection levels using only shot observations and
  confirmed sunk-ship information.
- `http.c` / `server.c`: bounded HTTP request parsing, form decoding, routing,
  Winsock2 listener, and responses.
- `render.c`: deployment, placement, combat, and CSS responses.
- `util.c`: dynamic response buffers, HTML escaping, URL decoding, and numeric
  input validation.
- `tests/test_game.c`: server-independent tests for board/game logic, AI,
  request parsing/routing, and hidden enemy-board rendering.

The HTTP server is intended for local play and is not production-ready. Games
remain in memory and only one game is active at a time; multiplayer and
persistent storage are not implemented.
