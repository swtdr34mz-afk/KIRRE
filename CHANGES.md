# Changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 3.5
- Fix: a note no longer rings on forever when the DAW ends it on another MIDI channel than it began, or begins it on two

## 3.4
- The filter envelope now opens the filter all the way: with CUTOFF closed and the envelope amount at its end it used to stop short of the top. The lower half of the amount knob is as before, the upper half reaches further. Your projects and presets sound as they did. <!-- no-announce -->

## 3.3
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 3.2
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 3.1
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 3.0
- A new face, rendered in 3D from the ground up: dark grey lacquer, silver caps with their own shadows, black keys that light up from inside, the knobs in clean rows on one grid
- Two names, one knob, as on the original: click the blue name under a knob and it sets that (LFO1 > Pitch, LFO2 > Width, Filter Balance, Noise HP and eleven more); click the white name to go back
- The filters' envelope has its own five knobs, both subs have theirs, and the filter types and sub waves each have their own key: far less switching back and forth
- A wide display in the middle: the patch, both waves and the curve of the selected filter; move a knob and it shows its name and value. Click a wave for all 128, or the name for the patch list
- The envelope is drawn as you set it, all six matrix slots are on one screen (click one to edit it), and the effects are a table: click a row and the five knobs above it are that effect's
- A "?" button: the manual, tooltips on and off
- The fader page wears the new colours

## 2.1
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.0
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 1.9
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.8
- ARP HOLD: switching HOLD off now also stops the arpeggio when HOLD was pressed while the keys were still down - every time, however often in a row

## 1.7
- Select keys: switching quickly between EFFECTS or MOD MATRIX keys no longer leaves several LEDs lit - always exactly one
- ARP HOLD: switching HOLD off stops what it held (with no key down the arpeggio ends), as on the hardware

## 1.6
- Select keys (SUBS, FILTERS, ENVELOPES, LFO, MOD MATRIX, EFFECTS): one LED lit per group - pressing another moves the light, the old one goes out (no more dim glow that looked like an LED stuck on)
- A key's LED glow is no longer cut off when the keys next to it are pressed quickly

## 1.5
- The patch browser and the other lists are as large and readable as in the other synths again, in KIRRE's dark look (they shrank with the window)

## 1.4
- Select keys (SUBS, FILTERS, ENVELOPES, LFO, MOD MATRIX, EFFECTS) all work alike now: the key springs back up, its LED full on = the part the knobs show, a dim glow = in use (an LFO's blinks dimly at its rate)
- A key can no longer stay drawn down after a release elsewhere; the MOD MATRIX keys no longer reach into their neighbours
- Click a wavetable screen for a list of all 128 wavetables (panel and fader page)
- Fader page: each oscillator shows its wavetable as on the panel; the lower dropdowns stay inside their boxes; FADER PAGE under the KIRRE name

## 1.3
- All select keys (SUBS, FILTERS, ENVELOPES, LFO, MOD MATRIX) work like EFFECTS now: the LED says that part is in use and goes off when it is not, the key held down shows which one the knobs edit. Before, the selected key stayed lit, which looked stuck.

## 1.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.6
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.5.16
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 0.5.15
- New: a small Ko-fi button beside the maker's plaque (and the cup has a rim now). <!-- no-announce -->

## 0.5.14
- Filter: the resonance gives out towards the very top, as an analogue filter's does - no piercing whistle with CUTOFF and RESONANCE all the way up. Self-oscillation below 10 kHz plays as before. <!-- no-announce -->

## 0.5.13
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.5.12
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 0.5.11
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.5.10
- Smoother knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs): filter sweeps without zipper noise <!-- no-announce -->

## 0.5.9
- Sound: a new output stage keeps big chords clean - a limiter rides the level instead of clipping, shrill highs tamed, never past -3 dBFS. <!-- no-announce -->

## 0.5.8
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 0.5.7
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.5.6
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.5.5
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 0.5.4
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.5.3
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 0.5.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.5.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 0.5.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - Kirre Wall (pad), Hollow Brass (poly) and Velvet Ladder Bass (bass). KIRRE is an instrument to learn, not a preset dispenser
- Already had KIRRE? Your own programs stay right where they are, and the old factory programs are kept for you in Programs/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 0.4.1
- Tooltips explain every control: hover a knob, key or fader for a line on what it does (from the new manual on the homepage).

## 0.4.0
- Delay: new PONG-PING mode, the right side can run at its own time (3/4, 2/3, 1/2 … 2x of the left), and a MONO switch – on the FADERS page (idea: MichealW)

## 0.3.14
- Fix: knobs and caps are fully solid - nothing shows through them anymore.

## 0.3.13
- New: VCM (patch menu > VCM): every voice gets its own small, fixed character - a few cents off, a filter a little brighter or darker, a touch louder or quieter - like a real instrument built from voice cards. OFF by default, so existing sounds stay as they are
- New: CLAP version in every download (Windows: put the .clap into C:\Program Files\Common Files\CLAP, Linux: ~/.clap; the Mac installer does it for you)
<!-- no-announce -->

## 0.3.12
- New: Cmd/Ctrl-click a knob or fader and type its value (Enter sets it, Esc or a click elsewhere cancels). Hovering a control now shows its name.

## 0.3.11
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.3.10
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 0.3.9
- Tests: a click test (wave, the effects in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 0.3.8
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 0.3.7
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 0.3.6
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 0.3.5
- Fix: your own patches stay selected. After WRITE (or loading one of yours) the panel no longer jumps back to the last factory patch, and a project or DAW preset now remembers which patch was open, yours included (Cubase). (Thanks for the reports on Discord!)

## 0.3.4
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.3.3
- EFFECTS: the LEDs now show which effects are on (lit = its MIX or gain is up), clearly - before, the selected key lit and an effect in use only glowed faintly. The key of the effect the knobs show stays held down.

## 0.3.2
Thanks MichealW for the careful listening and the report:
- PAN now reaches fully right too: hard right left a faint trace on the left side (the same for every bipolar knob, now -100 .. +100 % both ways).
- The ping-pong delay no longer leans left: its repeats started on the left and the right ones came quieter - now both sides get them equally loud.
- The pulse waves (and the 25 % pulse sub) without their DC: no more low thump under chords, especially with narrow pulse widths and PWM.
- New: NOISE HP in the COMMON section - a high pass on the noise (off, 20 Hz .. 8 kHz, 12 dB), to keep the lows out when stacking noise on a sound. DRIVE moved up next to FM.
- Double-clicking a knob (or a host's reset) now returns it to INIT's value, so an effect's MIX goes to off - before, it went back to the first patch's settings (the reverb back to about 20 %). A new instance still opens with Kirre Wall.

## 0.3.1
- Fix: the patch Dual Stereo Sweep no longer leans to the left - its two filters (one left, one right) now sit at the same level. (Thanks MichealW for the report!)

## 0.3.0

Asked for on Discord - thanks, MichealW:
- A far more tweakable EQ: low shelf, two sweepable mid bands each with its own Q, high shelf - every band with its own frequency (EQ LO and EQ HI on the panel, all ten on the fader page)
- A lusher reverb: stereo in, more diffusion, eight lines that each wander slowly and diffuse again inside the loop - denser and softer tails, no metallic ring, a gentle low cut

## 0.2.0

A new look, closer to real hardware:
- Matt silver knobs as on the Kyra (bead-blasted aluminium cylinders, the pointer running down the side), matt black VALUE, VOLUME and CUTOFF
- Ten years of use on the panel: the busy knobs and keys polished and nicked, their lines rubbed thin, the still ones dusty; print worn by the busiest controls, dust in the corners, worn walnut cheeks
- Every knob its own (no two alike)
- Matt black keys with crisp edges, quieter scales round the knobs
- Larger, clearer print
- A desk lamp's reflection on the panel, only where the coat is smoother

## 0.1.0

The first KIRRE: a virtual analog synthesizer in the spirit of the Waldorf Kyra.
- Two oscillator groups (saw, pulse and one of 128 single-cycle waves at once, each with its level), a sub under each, HYPERSAW, hard sync, FM, noise / ring mod
- DUAL MODE (two voices on each key, detune, stereo width), up to 32 voices, mono with legato glide
- Two ladder filters (LP / BP / HP, 12 or 24 dB), routed single, serial, parallel or dual stereo, with drive
- Three envelopes with SLOPE, three LFOs (16 shapes, tempo sync, mono / poly / random), a six-slot modulation matrix
- Arpeggiator: up, down, up & down, chord, random, 16 patterns, gate, its own tempo or the host's
- Effects: EQ, formant, distortion, phaser, chorus / flanger / doubler / slapback, delay, reverb
- MPE: each note its own pitch bend, pressure and slide
- 38 factory patches
- A desktop top in petrol metallic with copper print, aluminium knobs, walnut cheeks, an OLED and little screens for the waves and LFO shapes; select keys as on the Kyra, the fader page with every parameter, section zoom, MIDI learn with a right-click, the window's size kept
- Windows (VST3), Mac (VST3, AU, app; with the installer) and Linux (VST3, LV2, app)
