# HANDOFF: GUI reface (2026-12-22)

State: four studies rendered, waiting for a choice. Nothing in the plugin has changed yet.

- Pictures: `docs/reface/`. Scenes: `tools/reface/` (`desk.py` = the renderer, `a`..`d.py` = the four panels).
- Render: `pip install bpy cairocffi opencv-python`, then `python3 b.py out.png 2200 56 ["(x,y,w,h)"]`. Without arguments it only checks the layout
  (print on print, print on lines, controls into each other). Font paths at the top of `desk.py` point to this repo's and VORSPIEL's `fonts/`.
- Next: pick one, place the remaining controls, render the parts singly (knob variants, keys lit/unlit, faders, LEDs), rebuild `PanelView`.
- Parameter IDs stay as they are.
