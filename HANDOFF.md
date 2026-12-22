# HANDOFF: the new face (2026-12-22)

State: the panel is new (PR "The new face"). It is a 3D render: `tools/panel/panel.py` holds the layout, `desk.py` the renderer, `plates.py` packs the
pictures. How to: the top of `panel.py`. After a change of the layout: check, header, both renders, plates - in that order.

- `src/Plates.*` cuts parts out of the two pictures at the size shown; `src/PanelView.cpp` says what each part sets and draws the screens;
  the controls are in `src/PluginEditor.cpp`. The fader page (`src/Palette.cpp`) still draws itself.
- Parameter IDs are unchanged. Only on the fader page: the delay's right time and mono, the MPE bend range.
- Checks: `kr_ui_test` (second names, every parameter has a place, clicks land where the part is seen), `StandardTest` (`-DSWTD_STANDARD=ON`).
- The manual (homepage, `tools/manuals/content.py`, `manuals/kirre`) goes out with the release.
