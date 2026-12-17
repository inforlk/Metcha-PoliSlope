# Metcha PoliSlope: Module for VCV Rack 2

An 8-channel function generator. Eight rise/fall functions with variable curve,
each with its own oscillation that follows the function. One set of controls plays
all eight: **Span** decides which channels fire when, **Spread** gives each channel
its own times, levels and shapes, and **Cycle** turns them into LFOs, chains or
oscillators. Four span modes (Channel Index, Round, Parallel clock divider, Binary
Counter), Accumulate, submixing and a bipolar mode. 20 HP, brand *Metcha*.

![Metcha PoliSlope](res/preview.png)

📖 **Full manual:** [English](docs/MANUAL.md) · [Español](docs/MANUAL.es.md) · 🔊 [Audio examples](#audio-examples)

## Controls

**Activation**

| Control | What it does |
|---|---|
| ACTIVATE | Trigger / gate input. Each rising edge fires channels as chosen by the span mode. |
| ACCUMULATE | With a cable here, activations are held (channel lights orange) until a trigger arrives at ACCUMULATE, then all held channels fire together. |
| SPAN (+ attenuverter, CV) | Chooses the channels: in Channel Index the channel itself, in Round the step size, in Parallel the clock divisions, in Binary Counter the fastest channel. The CV is 0.5 V per channel with the attenuverter fully right. |
| MODE | Tap: next span mode. Hold 1 s: oscillation bias (unipolar / bipolar). |
| RESET | Round: back to channel 1. Parallel / Binary: restart the count. Channel Index: refire the selected channel. |
| INDEX | 0.5 V per channel of the last channel fired (channel 1 = 0.5 V, channel 8 = 4 V), 0 V when its function ends. Patch it into SPAN CV of another PoliSlope to link them. |

**Functions**

| Control | What it does |
|---|---|
| RISE / FALL (+ attenuverter, CV) | Rise and fall times, 1 ms to 20 s on the knob; CV goes beyond. |
| CURVE (+ CV) | Logarithmic (left), linear (12:00), exponential (right). Live for all channels. |
| STRENGTH (+ attenuverter, CV) | Output level, −9 V to +9 V; left of 12:00 inverts. |
| CYCLE | Tap: cycling on / off. Hold 1 s: Cycle ALL (purple) or Follow the Leader (pink). |
| CYCLE (gate) | Cycling while the gate is high (ignored when the button has cycling on). |

**Oscillation**

| Control | What it does |
|---|---|
| OSC (+ attenuverter, CV) | How much oscillation rides under each function, from none (plain function) to full (the oscillation shaped by the function). |
| RATE (+ attenuverter, CV) | Oscillation speed, 0.25 Hz (4 s per cycle) to 4 kHz. Attenuverter fully right with CV = 1 V/oct. |
| SHAPE (+ CV) | Falling saw (left), triangle (12:00), rising ramp (right). CV past the knob range goes towards noise (below) or square (above). |

**Spread and outputs**

| Control | What it does |
|---|---|
| SPREAD (+ CV) | Left favours channel 1, right favours channel 8, 12:00 off. The RISE, FALL, STRENGTH and OSC attenuverters set how much each is spread when their CV jack is empty; SHAPE is spread too. The CV scales Spread (5 V = knob). |
| 1 … 8 | The eight channel outputs. |
| CYCLE + MODE held 1 s | Submixing on (3 green flashes) / off (3 red flashes): each patched output also carries the unpatched channels to its left. |

When a CV is patched into RISE, FALL, STRENGTH, RATE or OSC, that parameter is no
longer spread: each channel takes the CV value at the moment it fires and keeps it
(modulation dissemination).

**Lights**

* SPAN window: white (Channel Index, bright white when ready to receive an index
  from another module), yellow / lime (Round right / left), blue (Parallel),
  magenta (Binary Counter).
* CYCLE bolt: purple (Cycle ALL) or pink (Follow the Leader). MODE bolt: orange
  in bipolar mode.
* Channel windows: green for positive output and red for negative, brightness
  following the voltage; white for the cursor; orange for held activations; blue
  for 1.5 s after turning SPREAD, showing how much each channel is spread.

Right-click menu: span mode, cycle mode, bipolar, submixing, and **Output 8:
polyphonic** (output 8 carries all eight channels as a polyphonic cable).

## Audio examples

Rendered with PoliSlope's own engine (`make demo`): each channel plays a filtered
saw (or, in example 6, the functions themselves are the sound), panned from left
(channel 1) to right (channel 8). 48 kHz stereo WAV. These are recordings of this
plugin, not of any hardware.

| File | Settings |
|---|---|
| [1-round-arpeggio.wav](demos/1-round-arpeggio.wav) | Round, clock 6 Hz, Span 1 step, then 2, then 3 (3 s each); Spread right |
| [2-parallel-divisions.wav](demos/2-parallel-divisions.wav) | Parallel, clock 8 Hz, Span turning from 12:00 to the right over 10 s |
| [3-binary-counter.wav](demos/3-binary-counter.wav) | Binary Counter, clock 8 Hz, Spread left |
| [4-follow-the-leader.wav](demos/4-follow-the-leader.wav) | Follow the Leader, one chain from channel 1 and a second from channel 5 at 4 s |
| [5-cycle-all-lfos.wav](demos/5-cycle-all-lfos.wav) | Cycle ALL, Spread fully right: eight LFOs at different speeds |
| [6-audio-oscillators.wav](demos/6-audio-oscillators.wav) | Round 3 steps, Osc full, bipolar, Rate in audio range, submixed into output 8 |

## Installing

1. Download the `.vcvplugin` for your system (Windows, Linux, or macOS Intel / Apple Silicon) from the [latest release](https://github.com/inforlk/Metcha-PoliSlope/releases/latest).
2. Copy it into the `plugins-<os>-<cpu>` folder of your Rack user folder (in Rack: *Help → Open user folder*).
3. Restart Rack. The module shows up in the browser as **Metcha PoliSlope** (brand *Metcha*).

## Building from source

1. Set up the build tools for your OS as described in the
   [VCV Rack plugin development guide](https://vcvrack.com/manual/Building#Building-Rack-plugins)
   and download the Rack SDK for your platform.
2. In the plugin folder:
   ```
   export RACK_DIR=/path/to/Rack-SDK
   make            # build the plugin
   make dist       # create dist/MetchaPoliSlope-<version>-<os>-<cpu>.vcvplugin
   make install    # copy it to your Rack plugins folder
   ```
3. Engine tests without opening Rack: `make test` (83 checks of the behaviour described in the manual: curves, retrigger, span modes, reset, spread, cycling, submixing, oscillation, index output, strength and stability).
4. Audio examples without Rack: `make demo` writes the WAV files to `demos/`.
5. CPU benchmark with Rack's compiler flags: `make bench` (about 0.35 % of one core at 48 kHz with all eight channels oscillating).

GitHub Actions (`.github/workflows/build-plugin.yml`) runs engine tests and builds all platforms on pushes to `main` and pull requests without changing any published release. For a test build, open **Actions → Build VCV Rack Plugin → Run workflow** and select `windows` (default) or `all`; the `.vcvplugin` files are available as workflow artifacts.

To publish an approved new version, update `plugin.json`, commit it to `main`, and push a new tag `v<plugin.json version>`. The workflow runs the tests, verifies all four packages, generates release notes from the commit history and publishes a new release. Existing releases are never overwritten.

## Files

| File | Contents |
|---|---|
| `src/PoliEngine.hpp` | Engine: 8 channels, curves, oscillation, span modes, cycling, submixing, index output. No Rack dependencies. |
| `src/MetchaPoliSlope.cpp` | Module: controls, CV, buttons, lights, panel widgets and menu. |
| `src/PoliLayout.hpp` | Component positions and light window shapes (generated). |
| `res/MetchaPoliSlope.svg` | Panel. |
| `res/components/*.svg` | Knobs, button and jack. |
| `tools/` | Scripts that drew the panel (`make_panel.py`, `positions.py`, `trace.py`), `make_layout.py` (generates `PoliLayout.hpp`) and `make_preview.py` (generates `res/preview.png`). |
| `tests/` | Tests (`make test`), audio examples (`make demo`) and benchmark (`make bench`). |

## Patch ideas

* **Arpeggiator:** a clock into ACTIVATE in Round mode, eight VCAs on one chord; turn SPAN to change the pattern.
* **Polyrhythms:** Parallel mode, a fast clock, SPAN to the right: eight divisions for eight drum voices.
* **Rhythmic counter:** Binary Counter with a clock: every channel is active half the time, each at its own rate.
* **Eight LFOs:** Cycle ALL with SPREAD fully right and the RISE / FALL attenuverters up: eight related LFOs.
* **Cascades:** Follow the Leader, fire one channel and let the chain run; fire another to start a second chain.
* **Polyphonic voice:** Output 8 polyphonic into a polyphonic VCA, one note per channel.
* **Linked modules:** INDEX of one PoliSlope into SPAN CV of a second one (attenuverter fully right, SPAN at 12:00, Channel Index mode).

### Example patch

[`patches/PoliSlope Basic.vcv`](https://github.com/inforlk/Metcha-PoliSlope/raw/main/patches/PoliSlope%20Basic.vcv) (click to download it, then open it with **File > Open**): SEQ3 plays a sequence; every note fires the next PoliSlope channel (Round mode), and Spread gives each note its own attack, decay, level and wobble. Submixing is on and only output 8 is patched, so it carries all eight channels into the VCF and VCA. Pick your own audio device in the AUDIO module.

## License

Copyright © 2026 Pablo. Licensed under the GNU General Public License v3.0 or later; see [LICENSE](LICENSE).
