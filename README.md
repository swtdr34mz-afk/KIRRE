# KIRRE

A virtual analog synthesizer by **swtdr34mz**, in the spirit of the Waldorf Kyra: two oscillator groups that sound
together (saw, pulse and one of 128 single-cycle waves each, a sub under each), the HYPERSAW, DUAL MODE, two ladder
filters with four routings, three envelopes with SLOPE, three LFOs, a six-slot modulation matrix, the arpeggiator and
seven effects - up to 32 voices, MPE. A desktop top in dark grey lacquer with white and light blue print, silver caps,
black keys that light up from inside, walnut cheeks and a wide OLED: rendered in 3D (`tools/panel`), every knob and key a model.
VST3 for Windows, VST3 / AU / Standalone for the Mac (with an installer), VST3 / LV2 / Standalone for Linux.

![KIRRE](docs/panel.jpg)

## Klang

- **OSC 1 / OSC 2:** Saw, Pulse (Width) und Wave gleichzeitig, jede mit eigenem Pegel ; 128 eigene Wellen in acht
  Familien (Basic, Analog, FM, Overtone, Vocal, Digital, Organ, Metal) – das Display zeigt die gewählten;
  Tune (±24 Halbtöne), OSC 2 mit Detune (±50 Cent); LFO 1 auf die Tonhöhe, LFO 2 auf die Pulsbreite.
- **SUB 1 / SUB 2:** unter jeder Gruppe ein Sub (Saw, Square, Pulse, Triangle; Grundton oder eine Oktave tiefer; Detune).
- **HYPERSAW:** OSC 1's Saw wird zu sechs Sägezähnen (Intensity, Spread, Sub: die äußeren zwei eine Oktave tiefer).
- **Dazu:** Osc Sync, FM (Welle von OSC 2 auf OSC 1), Noise oder Ring mit eigenem Pegel, Drive in die Filter.
- **DUAL MODE:** zwei Stimmen pro Taste, Detune und Width (Stereobreite).
- **FILTERS:** zwei Ladder-Filter, LP / BP / HP mit 12 oder 24 dB; Cutoff, Resonance, Env (EG 2), Key; Routing
  Single, Serial, Parallel oder Dual Stereo (Filter 1 links, Filter 2 rechts) mit Balance; LFO 2 / LFO 3, Velocity.
- **ENVELOPES:** Amp, Filter, Aux – Attack, Decay, Sustain, Release und Slope (der Sustain wandert weiter, solange
  die Taste gehalten wird).
- **LFO 1–3:** 16 Formen, 0,1–12,8 Hz oder im Tempo (Clock), Mono / Poly / Random, Delay (LFO 1, 2).
- **MOD MATRIX:** sechs Slots – Quelle (Mod-Rad, Velocity, Pressure, Slide, Key, LFOs, EG 2/3, Random), Ziel (27,
  u. a. Wavetable-Position, Pulsbreiten, Pegel, FM, Hypersaw, Cutoffs, Resonanzen, Drive, Pan, Filter-Balance), Amount.
- **ARPEGGIATOR:** Up, Down, Up&Down, Chord, Random über 1–3 Oktaven, 16 Patterns, Division, Gate, eigenes Tempo
  oder das der DAW, Hold.
- **EFFECTS:** EQ (Low-Shelf, zwei Mitten mit eigenem Q, High-Shelf, jede Frequenz frei; Zeilen *EQ Low* / *EQ High*), Formant, Distortion (Soft / Hard Rectifier, Bit Crusher I / II, Gnasher), Phaser, Chorus /
  Flanger / Doubler / Slapback, Delay (Stereo oder Ping-Pong, im Tempo), Reverb; ein Limiter am Ende.
- **Stimmen:** 8, 16, 24 oder 32; Mono mit Legato-Glide, Glide, Bend Range; **MPE** (Taste *MPE*: jede Note ihr
  eigenes Pitchbend, Pressure und Slide; Bend-Bereich 12/24/48 auf der Fader-Seite).
- **Patches:** Init und drei SIGNATURE-Sounds zum Auseinandernehmen; eigene Patches werden als Dateien gespeichert.

## Bedienung

- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Rechtsklick:** das Menü der DAW (MIDI Learn,
  Automation) – auf Reglern und Tasten. **CC 74** verschiebt die Cutoffs um die Reglerstellung herum, ohne sie
  festzuhalten (mit MPE: pro Note).
- **Zwei Namen, ein Regler** wie am Kyra: Steht unter einem Regler ein zweiter Name in Blau, stellt ein Klick darauf den Regler
  auf diese Funktion um (der Name wird hell hinterlegt); ein Klick auf den weißen Namen schaltet zurück.
- **Auswahl:** FILTERS (1 / 2), ENVELOPES (Amp / Aux; die Hüllkurve der Filter hat eigene Regler), LFOs (1–3). Die Taste des
  gewählten Teils leuchtet. **Route** schaltet das Routing der Filter weiter, die LEDs darunter lassen sich auch direkt anklicken.
- **MOD MATRIX:** alle sechs Slots stehen im Display; ein Klick darauf oder *Select* wählt den, den die drei Regler einstellen.
- **EFFECTS:** Tabelle mit allen acht Zeilen; Klick auf eine Zeile (oder die Pfeiltasten) legt sie auf die fünf Regler darüber,
  in ihrer Spalte steht, was jeder stellt. Eine LED zeigt, welche Effekte an sind.
- **Display:** Patch, beide Wellen und die Kurve des gewählten Filters; bewegt sich ein Regler, steht oben sein Name mit Wert.
  Klick auf den Namen (oder *Browse*): Patch-Liste (dort auch *Open patch folder* und *Import patches...*), Klick auf eine Welle:
  alle 128 Wellen; Mausrad: nächster Patch.
- **Das kleine Rad** unter dem Display stellt den zuletzt bewegten Parameter in Schritten, sonst den Patch. **Pfeile:** Patch
  zurück / vor, **Write:** speichern (Dokumente/KIRRE/Patches), **Compare:** gespeicherte Fassung gegen die bearbeitete.
- **Section-Zoom:** Auf den Namen einer Sektion klicken (eine Lupe erscheint) – sie kommt groß und scharf nach vorn.
  Zurück: das X, ESC, ein Klick daneben oder nochmal auf den Namen.

![Section-Zoom](docs/zoom.jpg)

- **Faders** (unter dem Display) schaltet auf die Fader-Seite um – alle Parameter auf einmal, ohne Auswahl, in
  derselben Fenstergröße. **panel** schaltet zurück.

![KIRRE mit Fadern](docs/panel-faders.jpg)

- Die Fenstergröße (an der Ecke ziehen) merkt sich das Plugin – im Projekt und für die nächste Instanz.

## Download

[Releases](https://github.com/swtdr34mz-afk/KIRRE/releases) → the newest → **KIRRE-<Version>-Windows.zip**,
**KIRRE-<Version>-macOS.pkg** (installer) / **…-macOS.zip** or **…-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `KIRRE.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, in der
  DAW die Plugins neu einlesen. Hersteller: swtdr34mz.
- **Mac:** `KIRRE-<Version>-macOS.pkg` doppelklicken – VST3, AU und App landen in den richtigen Ordnern, kein Terminal nötig.
  Beim ersten Mal: Systemeinstellungen → Datenschutz & Sicherheit → *Trotzdem öffnen*.
- **Linux:** `tar xzf KIRRE-<Version>-Linux.tar.gz`; `KIRRE.vst3` nach `~/.vst3/`, `KIRRE.lv2` nach `~/.lv2/`. `KIRRE` ist
  die Standalone-App.

## Building

    cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release

JUCE 8 comes from GitHub (or `-DKR_JUCE_DIR=/path/to/JUCE`). The engine (`dsp/`) is plain C; its tests:

    cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/[a-z]*.c -lm && ./demo

The factory patches are written in `tools/make_presets.py` (`python3 tools/make_presets.py > dsp/presets.c`;
`tools/calibrate.sh` evens out their levels). `tools/render` draws the panel without a DAW and checks it
(`kr_ui_test`: nothing on the panel in another's way).

Kyra is a trademark of Waldorf Music GmbH; KIRRE is an independent instrument, unofficial and not affiliated with Waldorf.
