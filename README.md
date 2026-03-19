# PFinal Alchemy Sandbox

## Build
- `make`

## Run
- `./sample`

## Controls
- `1/2/3/4`: select water/oil/acid/mana
- Left mouse drag: paint selected liquid
- Right mouse drag: erase selected liquid
- `g`: toggle terrain edit mode
- Terrain edit mode:
- Left mouse drag: carve/open terrain
- Right mouse drag: paint wall terrain
- `[` and `]`: brush radius down/up
- `-` and `=`: brush amount down/up
- `v`: cycle display mode
- `c`: contour toggle
- `m`: terrain mask overlay toggle
- `p`: pause
- `r`: reset liquids/effects/parameters (terrain edits are preserved)
- `z/x`: reaction scale down/up
- `t/y`: timestep down/up
- `5/6/7`: apply Calm/Volatile/Mystic preset
- `q` or `ESC`: quit

## Display Modes
- `v` mode 0: natural liquid color mix + glow/effect tint
- `v` mode 1: dominant-liquid map
- `v` mode 2: effect heatmap

## Reaction Table (Current Implementation)
- Water + Acid: acid converts to water on contact,
- Oil + Heat: burns oil and can cascade fire via generated heat
- Water + Mana: glow interaction with adjacent-water cascade behavior; consumes mana slowly and does not heat
- Acid + Mana: unstable toxic glow; consumes mana and raises heat
- Water + Heat: cools heated areas and consumes water while cooling
- Water + Oil: de-mixes overlap over time

## Presets
- `5` Calm: slower diffusion, weaker reactions, harder oil ignition
- `6` Volatile: faster diffusion, stronger reactions, easy ignition
- `7` Mystic: stronger mana diffusion/interactions and visible glow behavior

## Workflow Notes
- Simulation uses ping-pong textures (`Src`/`Dst`) with FBO update pass and display pass.
- Terrain mask is paintable at runtime via terrain edit mode.
- Reset (`r`) does not modify terrain layout.
- Input actions print to console for live tracking.

## Known Behavior
- With rapid painting near walls, some liquid may appear to brush near/onto boundaries; the simulation mask pass still constrains terrain cells.

## Acknowledgement
Boilerplate code received from Dr. Mike Bailey of Oregon State University for CS450/CS457