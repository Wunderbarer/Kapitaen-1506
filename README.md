# Kapitän 1506 (Projekt „Kapitaen1506“, CSSynth)

Bass-Synthesizer für **Synthwave und 80er-Feeling** – als **VST3-Plugin** (FL Studio, Cubase, Windows 11),
**Audio Unit** (macOS) und **Standalone-Programm**. Dritter im Bunde nach **Diplomat 1506** und **Admiral 1506**:
gleiche Optik (Neon-Regler, die heller leuchten, je höher der Wert steht), gleiche Bedienung (MIDI-Learn,
SOUNDBANKS / USER SOUNDS), gleiche Installation.

```
KAPITÄN                                                  Model 1506
© by Christian Saak
```

![Kapitän 1506](docs/kapitaen-1506.png)

## Klang

* **2 Oszillatoren** (Saw / Square / Pulse / Triangle / Sine, Oktave 32' – 4'), Osc 2 mit Halbton/Fein und **Hard Sync**
* **Sub-Oszillator** (Square oder Sine, 1 oder 2 Oktaven tiefer) und Rauschen
* **Unison** 1–4-fach mit DETUNE und **Stereo-Breite** (WIDTH)
* **Filter:** Transistor-Ladder **24 dB** (rund, fett) und **12 dB** (bissiger), **SVF 12** (weich), **SVF Band** (hohl);
  Resonanz bis zur Selbstoszillation (stimmt exakt auf die Cutoff-Frequenz), DRIVE, ENV AMT (bipolar),
  Key-Tracking, VEL>CUT, Hochpass
* Filter- und Verstärker-Hüllkurve (ADSR, analoges Kurvenverhalten, Neustart immer klickfrei)
* **MONO / LEGATO / POLY** (bis 8 Stimmen), GLIDE, BEND, analoge DRIFT
* LFO (Sinus, Dreieck, Saw auf/ab, Rechteck, S&H) auf Tonhöhe, Cutoff, Pulsbreite – frei oder **HOST SYNC**
* Ausgang: **Kompressor** (ein Regler), **MONO BASS** (alles unter 120 Hz mono, clubtauglich), VOLUME mit weichem Limiter

**Klangqualität:** Die Stimmen laufen intern **2-fach überabgetastet**. Die Oszillatoren arbeiten mit
BLEP-Glättung an jeder Sprungstelle, auch beim Hard Sync (Aliasing im Hörbereich unter −56 dB, gemessen),
die Filter sind Zero-Delay-Feedback-Modelle mit Sättigung.

## Arpeggiator / Bass-Sequenzer

Einschalten mit **ARP ON**, Taste halten – fertig. **HOST SYNC** = Takt und Position der DAW (der Arp rastet auf
den Takt ein, Schritt 1 liegt auf der Eins); aus = eigenes Tempo (Regler TEMPO), Start mit der ersten Taste.
**LATCH** hält das Muster nach dem Loslassen.

* **STEPS:** 4, 8 oder 16 · **RATE:** 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32 · **OCTAVES:** 1–4 · GATE, SWING, ACCENT
* **MODE:** UP, DOWN, UP/DOWN, PLAYED, RANDOM, **PEDAL** (tiefster Ton im Wechsel – mit einer Taste: Oktav-Bass),
  **LINE** (spielt die tiefste Taste, die **PITCH-Spur schreibt die Basslinie** – ideal für Synthwave-Bässe)

Jeder Schritt hat eigene Werte (Spuren oben umschalten, mit der Maus zeichnen):

| Spur | Wirkung |
|---|---|
| VELOCITY | Anschlagstärke (Lautstärke + Filter) |
| CUTOFF | Filter-Versatz pro Schritt (± 3 Oktaven) |
| PITCH | Transponierung in Halbtönen (± 24, Mausrad = 1 Halbton) |
| GATE / TIE | Notenlänge; ganz oben = **TIE**: Note läuft in den nächsten Schritt |
| MOD | frei zuweisbar (MOD LANE >): Resonance, Filter Decay, Drive, Pulse Width, Osc 2 Level, Sub Level, **Delay Throw** (nur markierte Schritte gehen ins Delay) |
| CHANCE | Wahrscheinlichkeit, dass der Schritt spielt |
| RATCHET | Schritt 2-, 3- oder 4-mal anschlagen (Rolls, Fills) |
| ON / SLIDE / ACCENT | Schritt an/aus · in den Schritt gleiten (303-Slide) · Akzent (lauter, heller, kürzerer Filter-Decay) |

Doppelklick auf einen Balken = Standardwert. Der laufende Schritt ist gelb umrandet.

## Arp-Muster als MIDI-Clip in die DAW ziehen

Unten rechts im Arp-Bereich: **DRAG MIDI** mit der Maus packen und in FL Studio in die Playlist oder die Piano Roll
ziehen (Cubase: auf eine Instrumentenspur). Daneben wählst du:

* **LAST KEYS** (die zuletzt gegriffene Taste bzw. der zuletzt gegriffene Akkord) oder einen festen Grundton **ROOT C3 … B3**
* die Länge: **1, 2, 4 oder 8 Takte**

Der Clip wird nicht nachgebaut, sondern von der echten Arp-Engine durchgespielt: Modus, Oktaven, Swing, Ratchets,
Pausen, TIE und CHANCE (gewürfelt wie beim Abspielen) landen exakt so im Clip. VELOCITY wird zur Velocity,
ACCENT hebt sie an, SLIDE und TIE werden zu leicht überlappenden Noten (in MONO/LEGATO gleitet der Synth dann).
**Klick ohne Ziehen** speichert den Clip als Datei in `Dokumente\CSSynth\Kapitaen 1506 MIDI`.

Wichtig: Spielt der Clip wieder in den Kapitän, dann mit **ARP OFF** – sonst arpeggiert der Arp die Clip-Noten
noch einmal. Die CUTOFF- und MOD-Spur lassen sich als Noten nicht abbilden; wer genau diese Filterbewegung
braucht, lässt den Arp laufen und nutzt den Clip zum Weiterbearbeiten der Linie.

## Soundbank „Kapitaen 99 Sounds“

Im Ordner `Soundbanks` liegt `Kapitaen 99 Sounds.kap1506bank`: oben rechts **SOUNDBANKS > LOAD BANK** (oder die Datei
ins Fenster ziehen). 62 Sounds bringen ein Arp-Muster mit – **eine Taste halten**. Die Bank nutzt jede Möglichkeit des
Kapitän mindestens einmal: alle Wellenformen beider Oszillatoren, alle Sub-Typen, Unison 1–4, alle Filtertypen, alle
LFO-Formen und -Notenwerte, MONO/LEGATO/POLY, alle Effekte (Delay mit jedem Notenwert, frei und Ping-Pong),
alle Arp-Modi, Raster, Schrittzahlen, Oktaven und alle sieben Mod-Ziele sowie Ratchet, Slide, Tie, Chance, Swing und Latch.
Einzige Ausnahme ist die Oktavlage 32': sie klingt erst, wenn man hoch auf der Tastatur spielt, und taugt deshalb
nicht für einen Werks-Bass. Alle 99 Sounds sind mit der echten Klangerzeugung geprüft (keine Übersteuerung,
keine hängenden Noten, Lautstärke innerhalb von knapp 5 dB).

* **Pluck:** Pluck Outrun, Pluck Night Grid, Pluck Neon Octave, Pluck Glass Edge, Pluck Funk Machine, Pluck Gallop, Pluck Short Fuse, Pluck Velocity Wave, Pluck Swing Coast, Pluck Triplet Cruise, Pluck Random Lights
* **Sub:** Sub Neon Floor, Sub Pure Sine, Sub Deep Two, Sub Square Floor, Sub Offbeat, Sub Low Octave, Sub Eighths, Sub Breath
* **Fat:** Fat Midnight, Fat Turbo 16, Fat Unison Stack, Fat Brass Bass, Fat 16 Foot Wall, Fat Pairs, Fat Three Step, Fat Updown Chase, Fat Slow Filter, Fat Down Runner
* **Pulse:** Pulse Cruiser, Pulse Arcade, Pulse Narrow Bite, Pulse PW Sequence, Pulse Cop Show, Pulse Munich, Pulse Square Chord, Pulse Sample Hold, Pulse 4 Foot Ping
* **Sync:** Sync Laser Grid, Sync Sweep LFO, Sync Octave Pedal, Sync Metal Line, Sync Hard Run, Sync Chord Stab, Sync Phase Shift
* **Acid:** Acid Square Squelch, Acid Resonance Ride, Acid Decay Lane, Acid Tie Walker, Acid Hard Clip, Acid Chance Line, Acid Ladder 12
* **Reese:** Reese Wide Four, Reese Duo, Reese Throw, Reese Flanged, Reese Wobble, Reese Neon Chance, Reese Drift
* **Hollow:** Hollow Tube, Hollow Velvet, Hollow Bounce, Hollow Smooth Line, Hollow High Pass
* **Dark:** Dark Pulse Line, Dark Fold, Dark Hard Clip, Dark Industrial, Dark Sub Distort, Dark Tremor, Dark Gallop Fold
* **Mod:** Mod Vibrato Bass, Mod Midnight Throw, Mod Sub Pump, Mod Phaser Drift, Mod Jet Flanger, Mod Ratchet Storm, Mod Free Delay, Mod 32nd Rush
* **Poly:** Poly Stack, Poly Stab 80s, Poly Pluck Keys, Poly Soft Pad Bass
* **Glide:** Glide Lead Bass, Glide Sunset Line, Glide Portamento, Glide Slide Funk, Glide Falling Line, Glide Octave Leap, Glide Bend Wide, Glide Tie Groove, Glide Quarter Pulse
* **Extra:** Extra Triangle Bass, Extra Sine Stack, Extra Noise Hit, Extra Latch Pedal, Extra Free Tempo, Extra 4 Octave Run, Extra Big Reverb

Die Bank wird mit `tools/make_bank.cpp` erzeugt (`g++ -std=c++17 tools/make_bank.cpp -o make_bank` und dann `make_bank "Kapitaen 99 Sounds.kap1506bank"`).

## Zufall

* **RANDOM SOUND** – neuer Klang, das Arp-Muster bleibt. Gewürfelt wird nicht blind, sondern zuerst ein Bass-Typ
  (Pluck, Sub, Saw, Square, Sync, Acid, Reese, Hollow) und dann nur in Bereichen, die für diesen Typ funktionieren;
  Effekte bleiben dezent, die Lautstärke ausgewogen.
* **RANDOM ARP** – neues Muster, der Klang bleibt: Rhythmus-Vorlagen, Betonung auf den Zählzeiten,
  Intervalle aus Moll/Dorisch mit Motiv-Wiederholung, sparsame Slides/Ratchets, Cutoff-Kurve.
* **VARY ARP** – verändert das aktuelle Muster nur an 3–5 Stellen.
* **UNDO** – nimmt die letzten Zufalls-Schritte zurück (bis zu 30).

Gefällt ein Ergebnis: **USER SOUNDS > SAVE**.

## Effekte

Distortion (Soft/Hard/Fold, 4-fach überabgetastet) → Kompressor → Chorus → Phaser → Flanger → **Delay**
(Ping-Pong, **HOST SYNC** mit Notenwerten, Echos ohne Tiefbass) → Reverb → Mono-Bass.

## Sounds speichern

Wie beim Diplomat zwei Bänke (oben rechts):

* **SOUNDBANKS** – 34 Werks-Sounds (FACTORY) und geladene Soundbank-Dateien (`.kap1506bank`, LOAD BANK oder ins Fenster ziehen)
* **USER SOUNDS** – eigene Sounds: **SAVE** (Name eingeben; Klang **und** Arp-Muster werden gespeichert, MIDI-Zuordnung auf Wunsch),
  IMPORT (`.kap1506`), DELETE, **EXPORT BANK** (alle eigenen Sounds als eine Datei zum Weitergeben)

Ordner: `Dokumente\CSSynth\Kapitaen 1506 Sounds` und `Dokumente\CSSynth\Kapitaen 1506 Banks`.
Im DAW-Projekt wird der komplette Zustand ohnehin mitgespeichert.

## MIDI-Learn (Oxygen 61 Pro)

Rechtsklick auf einen Regler > **MIDI Learn**, dann den Regler am Keyboard bewegen – oder unten **MIDI LEARN: ON**
und nacheinander Regler anklicken. Voreinstellung: CC 74 Cutoff, 71 Resonance, 73 Env Amount, 72 Filter Decay,
75 Drive, 5 Glide, 76 Arp Gate, 77 Arp Swing, 78 LFO > Cutoff, 80/83 Distortion, 81 Comp, 91 Reverb, 93 Chorus,
94 Delay, 7 Volume. Mod-Rad = Vibrato, Aftertouch = Filter.

## Bauen über GitHub

1. Neues Repository anlegen (z. B. `Kapitaen1506`) und den **Inhalt dieses Ordners** hochladen
   (wichtig: der Ordner `.github` muss mit hoch – im Explorer ggf. „Ausgeblendete Elemente“ einblenden).
2. Der Reiter **Actions** baut automatisch Windows und macOS (ca. 10–15 Minuten) und lässt dabei die Tests laufen.
3. Fertige Pakete unten im Lauf unter **Artifacts**: `Kapitaen-1506-Windows-x64` und `Kapitaen-1506-macOS-Universal`.
4. Optional: Ein Tag `v1.0.0` erzeugt automatisch ein Release mit beiden ZIPs.

## Installation

* **FL Studio (Windows):** ZIP entpacken, `Install_VST3.bat` per Rechtsklick **als Administrator** ausführen.
  In FL Studio: Options > Manage plugins > Find installed plugins. Erscheint als **Kapitaen 1506** (Hersteller CSSynth).
* **Cubase:** `Install_Cubase.bat` doppelklicken (fragt selbst nach Administratorrechten), danach in Cubase
  Studio > VST-Plugin-Verwaltung > Aktualisieren.
* **macOS:** `Install_macOS.command` doppelklicken (ggf. Rechtsklick > Öffnen). Installiert VST3 und AU.
* **Standalone:** liegt im Ordner `Standalone`; Audio-Einstellungen (z. B. Yamaha Steinberg ASIO für das UR242) über das Optionsmenü.

Der Dateiname schreibt sich ohne Umlaut (`Kapitaen 1506`), damit Installationsskripte und alle DAWs sicher damit
umgehen; in der Oberfläche steht **KAPITÄN**.

## Lokal bauen

```
cmake -S . -B build -DKAPITAEN_BUILD_TESTS=ON
cmake --build build --config Release
```

Tests: `arp_test` (Arp-Timing im Host-Takt und frei, Swing, Ratchets, Chance, Modi, TIE/SLIDE, Latch, MIDI-Clip) und
`render_test [ordner]` (rendert alle Werks-Sounds als WAV und prüft 160 Zufalls-Sounds auf Stille, Übersteuerung,
NaN und hängende Noten).

## Werks-Sounds

Spielbar: Init, Kapitaen Classic, Neon Sub, Pulse Cruiser, Rubber Square, Reese 1986, Sync Blade, Darkwave Drive,
Velvet Deep, Hollow Band, Glide Lead Bass, Poly Stack.
Arp (eine Taste halten): Outrun Octaves, Night Drive 16th, Munich Pump, Gallop Runner, Laser Grid, Acid Harbor,
VHS Offbeat, Chrome Chase, Turbo Ratchet, Midnight Throw, Triplet Drift, Darkwave Pulse, Coastline Sway,
Synthwave Funk, Pedal Motor, Neon Chance, Tie Walker, Arcade Bounce, Retro Cop Show, Neon Random, Cyber Sequence,
Sunset Glide.

Schriftarten: Orbitron, Audiowide, Rajdhani (SIL Open Font License, siehe `Resources/Fonts/OFL-Licenses.txt`).
Framework: JUCE 8 (wird beim Bauen automatisch geladen).
