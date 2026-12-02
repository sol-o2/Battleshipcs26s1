# Frontier Fleet Simulation - Visual Direction

## Research and access notes

The four requested references were attempted before implementation, but none
could be visually inspected in this environment. Direct page/image fetches
failed with DNS-resolution errors; browser navigation to the ArtStation page
failed for the same reason. The unavailable references were:

1. [Titanfall 2 UI concepts](https://magnethead.artstation.com/projects/zoK2w)
2. [Titanfall 2 main menu](https://content.instructables.com/FFY/Z1VN/IV0AAJOK/FFYZ1VNIV0AAJOK.png)
3. [Titanfall 2 multiplayer lobby](https://www.pcgames.de/screenshots/1280x1024/2016/08/Titanfall2_MP_06-pc-games.png)
4. [Titanfall 2 cockpit HUD](https://i0.wp.com/therefinedge.com.au/wp-content/uploads/2016/11/Titanfall-2-Review-Screenshot-Wallpaper-BT-7274.jpg?ssl=1)

Text-only search indexing identified Titanfall 2 menu, multiplayer lobby,
matchmaking, loading-screen, and end-of-match imagery, but did not expose the
screens themselves. Therefore no screenshot-specific claims about exact
typography, colors, spacing, or composition are presented as observed facts.
The design below is an original implementation direction informed by the
reference topics and the visual requirements in the project brief. A later
visual review with the source images available should validate or refine it.

## Design intent

Make the browser feel like a local Frontier fleet operations console: grounded,
industrial, mission-focused, and readable under pressure. The game board is
the primary work surface. Controls and telemetry are supporting instruments,
not decoration. Use Titanfall 2 as a high-level inspiration only; do not copy
official logos, faction insignia, character art, proprietary layouts, or
distinctive game assets.

## Typography

- Use a condensed system sans-serif for display headings:
  `"Bahnschrift", "Arial Narrow", "Segoe UI", sans-serif`.
- Use the same clean system family for ordinary labels and body copy.
- Use `"Consolas", "Courier New", monospace` for coordinates, counts, seeds,
  status codes, and compact technical labels.
- Keep uppercase and letter spacing for short labels only. Explanatory copy
  remains sentence case and comfortably readable.
- Avoid external fonts and icons so the local application has no network
  dependency.

## Color system

| Role | Color | Use |
| --- | --- | --- |
| Deep background | `#101419` | Main canvas |
| Secondary surface | `#171E24` | Navigation and integrated panels |
| Elevated panel | `#202931` | Primary controls and board frames |
| Raised surface | `#27323B` | Selectable/focused component states |
| Primary text | `#E8EAEC` | Headings and essential values |
| Secondary text | `#A3ABB1` | Supporting labels and descriptions |
| Muted text | `#75818A` | Coordinate keys and low-priority metadata |
| Industrial orange | `#E88B3A` | Primary actions, active state, outgoing hits |
| Secondary amber | `#D4A15B` | Caution and deployment state |
| Friendly blue | `#6E9FB9` | Friendly hull and local status |
| Warning red | `#C65B48` | Incoming impact and defeat state |

Orange is a deliberate action/highlight color, not a general body-text color.
Friendly and hostile information also uses labels, line styles, and symbols so
that color is never the only distinction.

## Panels and controls

- Prefer squared geometry, thin neutral rules, small corner cuts, and restrained
  accent strips over rounded cards or glowing outlines.
- Group related telemetry inside a shared panel or strip; do not turn every
  value into a separate floating card.
- Use compact technical headers and a clear primary action per screen.
- Keep inputs visibly native and keyboard-operable, with strong focus outlines
  and touch-sized form controls.
- Use subtle hatch/line patterns for tactical structure, not noisy backgrounds
  or random serial-number decoration.
- Use CSS-generated marks and text symbols only; no external artwork or icon
  libraries.

## Screen composition

### Command / deployment configuration

- Establish “FRONTIER COMMAND” and “FLEET TACTICAL SIMULATION” as the original
  system identity.
- Keep navigation compact and integrated into the page rather than using a
  large decorative masthead.
- Make the deployment title and seed/difficulty form the first visual focus.
- Put system readouts (10×10 grid, five vessels, 17 hull sections, seed mode)
  in a secondary panel so they support, rather than compete with, the form.
- Show the server-selected difficulty and its five-level scale. The project
  prohibits JavaScript, so the name is rendered from server state rather than
  changing live while a slider is moved.

### Fleet deployment

- Let the 10×10 board remain the dominant visual surface.
- Label columns A-J and rows 01-10. Give friendly hull cells a blue-toned
  treatment plus visible ship identifiers and section divisions.
- Present the fleet as a deployment manifest with designation, hull length,
  and READY/DEPLOYED state.
- Keep ship, coordinate, and heading controls together in a normal POST form.
  Without JavaScript, placement uses the form rather than drag-and-drop.
- Do not display the computer board during this phase.

### Engagement / tactical HUD

- Place operation designation and active/complete status above the boards.
- Keep turn, seed, and difficulty in a short status strip.
- Display friendly and hostile 10×10 grids side by side on desktop and stacked
  on narrow screens. The grids and their coordinates outrank decoration.
- Use `X` for impacts and `O` for misses, with different border/pattern
  treatments for incoming and outgoing fire. Keep untouched hostile ship
  positions concealed.
- Put elapsed time, player and computer shot totals, and remaining fleets in a
  compact lower telemetry strip. Spent-case marks supplement, but do not
  replace, the numeric shot count.
- Render elapsed time from the server at each page view. With JavaScript and
  timed refreshes both prohibited, it cannot tick continuously while the page
  is idle; navigation or the next form response updates it.

### Mission debrief

- Give victory and defeat distinct, restrained orange and warning-red states.
- Present mission outcome first, followed by elapsed time, total shots,
  surviving fleets, seed, and difficulty.
- Use the existing `GameState` values only; do not imply statistics that the
  game engine does not track.

## Accessibility and responsive behavior

- Use semantic headings, navigation, tables, labels, and forms.
- Provide a skip link, visible keyboard focus, readable contrast, and accessible
  names for target buttons and grid state.
- Convey hit/miss/friendly/hostile state with text or shape as well as color.
- Keep both boards side by side when there is room; stack them before cells
  become difficult to read. Reduce cell sizing carefully on narrow screens and
  avoid page-level horizontal overflow.
- Respect `prefers-reduced-motion`; the interface should not depend on motion.

## Implementation constraints

All markup and styles are generated by C in `src/render.c`; CSS is served at
`/style.css`. Do not add JavaScript, separate HTML/CSS assets, external fonts,
remote images, or frontend frameworks. State-changing controls use standard
HTML POST forms and the existing POST/Redirect/GET flow. Keep game rules and
`GameState` unchanged for visual-only work.
