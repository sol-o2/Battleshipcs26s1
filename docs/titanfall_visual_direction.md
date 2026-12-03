# Titanfall-inspired visual direction

This is the required visual specification for future interface changes. It is
based on the three screenshots supplied with the project task: a Pilot cockpit
HUD with an objective waypoint, a multiplayer menu, and the campaign main
menu. These references were inspected directly. The implementation should
translate their interface language into an original fleet-control terminal,
not reproduce game logos, characters, artwork, or extracted assets.

## What the references show

### Pilot cockpit HUD

The gameplay view remains dominant, with sparse information anchored near
screen edges. A compact objective block pairs a boxed key prompt with a warm
amber label, bright instruction text, and a small distance readout. Thin
angular guides and a central reticle add precision without obscuring the view.
A blue-framed pilot communication panel sits high on the right, while small
weapon and status indicators are grouped along the lower edge. The typography
is clean, compact sans-serif; technical labels and values are smaller than
the primary instruction.

### Multiplayer menu

Large uppercase menu choices are aligned on the left over a softly blurred
character scene. The active choice is bright and clearly selected; inactive
options are subdued rather than boxed into separate cards. A small inverse
highlight marks the current sub-option. Dense network and status information
occupies a translucent dark panel near the bottom, with warm amber reserved
for time-sensitive or selected information. The character remains the main
visual anchor and the interface leaves generous negative space around it.

### Campaign main menu

The menu is left anchored over a dark blue scene with restrained cyan details
and warm sparks. A large geometric title sits above the menu stack. The
current option is bright white, secondary options are grey, and the selected
sub-action is smaller and tightly attached to the active option. Small status
and controller prompts are grouped at the bottom instead of competing with
the primary choices.

## Visual system

### Typography

- Prominent headings: `"Bahnschrift", "Arial Narrow", "Segoe UI", sans-serif`,
  bold and condensed where supported.
- Ordinary copy: `"Segoe UI", Arial, sans-serif`, with readable line height.
- Telemetry, coordinates, identifiers, and technical labels:
  `"Consolas", "Courier New", monospace`.
- Use uppercase and letter spacing for short labels only. Keep explanatory
  copy in sentence case.
- Use system-installed fonts only; no external font requests.

### Colour

| Role | Colour |
| --- | --- |
| Deep background | `#101419` |
| Secondary background | `#171E24` |
| Elevated panel | `#202931` |
| Primary text | `#E8EAEC` |
| Secondary text | `#A3ABB1` |
| Muted text | `#6D7881` |
| Active / priority orange | `#E88B3A` |
| Secondary amber | `#D4A15B` |
| Friendly signal blue | `#6E9FB9` |
| Warning / hostile impact | `#C65B48` |
| Tactical grid | `#26343D` |
| Fine borders | `#3A454F` |

Use orange for active selections and priority actions, not as the colour of
every label or surface. Blue identifies friendly telemetry; warm red marks
impact or danger. Pair colour with symbols, labels, or patterns so game state
is never communicated by colour alone.

### Panels, separators, and markers

- Prefer flat, dark, square-cornered or lightly chamfered surfaces over
  rounded dashboard cards.
- Use fine grey borders, compact section rules, and a short accent strip to
  establish hierarchy. Reserve brighter borders for active focus/selection.
- Use restrained tonal layers and subtle diagonal or grid texture; avoid
  neon glow, large gradients, and decorative noise.
- Create original geometric markers with CSS or text characters. Do not copy
  faction marks or official Titanfall iconography.
- Keep dense telemetry close to its relevant board or operation heading.

## Translation into Battleship

- **Deployment:** Present the seed and difficulty as a local simulation
  configuration. Make the current threat profile obvious and keep the
  initialize action visually primary.
- **Placement:** Treat the 10 × 10 player board as the tactical map and the
  ship roster as a deployment manifest. Show each vessel's length and whether
  it is ready or already on-grid.
- **Combat:** Keep both 10 × 10 boards as the visual focus. Use a compact
  operation/status rail above them and a grouped telemetry strip below them.
  Friendly and hostile sides receive distinct labels and visual markers;
  untouched hostile ship positions remain hidden.
- **Mission debrief:** Summarize only values available in `GameState`:
  outcome, elapsed time, shots, surviving/remaining ships, seed, and
  difficulty. The supplied screenshots do not include an end-of-match screen,
  so this is an original extension of the established hierarchy, not a claim
  of matching an unseen reference.
- **Responsive behaviour:** Keep boards side by side when they remain
  readable, stack them on narrow screens, and preserve coordinate visibility
  and keyboard focus.

All markup, styling, and any progressive-enhancement JavaScript must be
generated and served by C. Use the existing renderer and string-buffer
utilities. Do not add separate HTML, CSS, or JavaScript files, external
libraries, or copyrighted assets.
