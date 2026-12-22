# HANDOFF: GUI reface (2026-12-22)

State: study 1 (the grey one) is chosen, reworked on a mirrored grid as `tools/reface/e.py` (picture `docs/reface/KIRRE-1b-symmetrisch.jpg`), waiting for the go.
Nothing in the plugin has changed yet. `python3 e.py` also measures the symmetry (columns, pitches, margins).

- Pictures: `docs/reface/`. Scenes: `tools/reface/` (`desk.py` = the renderer, `a`..`d.py` = the four panels).
- Render: `pip install bpy cairocffi opencv-python`, then `python3 b.py out.png 2200 56 ["(x,y,w,h)"]`. Without arguments it only checks the layout
  (print on print, print on lines, controls into each other). Font paths at the top of `desk.py` point to this repo's and VORSPIEL's `fonts/`.
- Next: render the parts singly (knob variants, keys lit/unlit, faders, LEDs), rebuild `PanelView`.
- Parameter IDs stay as they are.
