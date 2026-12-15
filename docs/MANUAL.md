# Metcha PoliSlope: Manual

[Español](MANUAL.es.md) · [Back to README](../README.md)

Metcha PoliSlope is an 8-channel function generator for VCV Rack 2. Each channel
makes a **function**: a rise and a fall with a variable curve. Under each function
there can be an **oscillation** that the function shapes. All eight channels share
one set of controls; **Span** decides which channels fire, **Spread** makes them
different from each other, and **Cycle** makes them repeat.

## 1. Channels and functions

* A channel starts its function when it is **activated**: it rises from its current
  level to the top in the RISE time, then falls to 0 in the FALL time.
* Activating a channel while it is rising does nothing. Activating it while it is
  falling starts a new rise from the level it has reached (no jump).
* **RISE / FALL:** 1 ms (fully left) to 20 s (fully right), exponential. CV adds to
  the knob: 8 V covers the whole range and can go beyond it in both directions.
* **CURVE:** logarithmic (left), linear (12:00), exponential (right). The same curve
  is used by every channel. CV: 5 V = from 12:00 to the end. It acts at once on
  all channels.
* **STRENGTH:** level of every output, −9 V to +9 V. Left of 12:00 the function is
  inverted. CV (through its attenuverter): 5 V = from 12:00 to the end.
  When the CV (or Spread) takes STRENGTH past the end of the knob and submixing is
  off, a DC offset is added and the function shrinks until only DC is left (past
  the left end: an inverted function over a positive DC offset).
* Outputs **1 … 8** carry the eight channels. The green / red channel windows
  show the voltage of each output.

## 2. Span modes

Tap **MODE** to go through the four modes. The SPAN window shows the mode. Each
mode change restarts the count and the cursor.

### Channel Index (white)

SPAN points at one channel: 12:00 none, turning right channels 1 → 8, turning left
channels 8 → 1. The selected channel is shown with a white cursor.

* With nothing in ACTIVATE, pointing at a channel fires it, so sweeping SPAN (or a
  CV into SPAN) plays the channels.
* With a cable in ACTIVATE, the selected channel fires on each trigger.
* RESET refires the selected channel.
* SPAN CV is 0.5 V per channel with its attenuverter fully right, so the INDEX
  output of another PoliSlope selects the same channel here. The SPAN window turns
  **bright white** when the module is ready for that: SPAN attenuverter fully
  right, SPAN at 12:00, nothing in ACTIVATE, ACCUMULATE or RESET.

### Round (yellow / lime)

Each trigger at ACTIVATE fires the channel under the cursor and moves the cursor
by the number of steps set by SPAN: 1 step plays every channel in turn, 2 steps
every second channel, up to 7. Right of 12:00 (yellow) the cursor moves right,
left of 12:00 (lime) it moves left; at 12:00 it stays on the same channel.
RESET takes the cursor back to channel 1.

### Parallel (blue)

A clock divider. Every trigger at ACTIVATE fires each channel whose division
comes up. At 12:00 every channel is /1. Turning right gives channel 8 the largest
division (up to /16 on the knob) with smaller ones towards channel 1; turning left
does the same with channel 1 largest. CV can push SPAN further (up to /31). RESET
restarts all dividers.

### Binary Counter (magenta)

Every trigger at ACTIVATE adds 1 to a binary counter. Every channel has one bit
of the counter and fires on each trigger while its bit is 1, so each channel is
active half of the time, each at its own rate. SPAN chooses the channel with the
fastest bit (12:00 or the first position: channel 1, counting to the right; a
channel further right makes the bits count both ways from it; turning left
starts from channel 8). Channels further away from it have longer runs on and off.
RESET clears the counter.

## 3. Accumulate

With a cable in ACCUMULATE, activations from ACTIVATE are held instead of fired:
the held channels light orange. A trigger at ACCUMULATE fires all held channels
together. While the ACCUMULATE gate is high, activations pass straight through.
Tip: a clock divided by 2 into ACCUMULATE plays notes in pairs in Round or
Channel Index mode.

## 4. Cycle

* Tap **CYCLE** to start or stop cycling. Hold it 1 s to switch between the two
  cycle modes. The CYCLE bolt lights while cycling: purple for Cycle ALL, pink
  for Follow the Leader.
* **Cycle ALL:** every channel fires again at the end of its fall: eight LFOs.
  When cycling starts in this mode all eight channels start at once.
* **Follow the Leader:** the end of a channel's fall fires the next channel to its
  right (8 goes back to 1). Fire one channel to start a chain; fire more channels
  to run several chains. Refiring a channel before its fall ends delays the chain.
* **CYCLE gate input:** cycling while the gate is at 1 V or more. It is ignored
  while the button has cycling on.

## 5. Oscillation

* **OSC:** how much oscillation rides under each function. Fully left: only the
  function. Fully right: the whole oscillation, shaped by the function. CV: 8 V =
  the whole knob.
* **RATE:** 0.25 Hz (4 s per cycle) to 4 kHz. With the RATE attenuverter fully
  right, the RATE CV tracks 1 V/oct.
* **SHAPE:** falling saw (left), triangle (12:00), rising ramp (right). CV: 10 V =
  the whole knob; past the left end the wave turns into noise, past the right end
  into a square. Acts at once on all channels.
* **Bias** (hold MODE 1 s, MODE bolt orange when bipolar): unipolar (default) for
  tremolo and amplitude modulation; bipolar centers the oscillation around 0 V and
  runs it 2 octaves faster, for vibrato, FM and audio.
* The oscillation phase restarts when a channel fires from rest.

## 6. Spread and modulation dissemination

* **SPREAD** makes the channels different. At 12:00 all channels are equal.
  Turning right spreads more towards channel 8, turning left towards channel 1.
  While you turn SPREAD the channel windows show the spread in blue for 1.5 s.
* The RISE, FALL, STRENGTH and OSC attenuverters set how much of the spread goes to
  each of those parameters, as long as their CV jack is empty. SHAPE is spread too
  (its CV is not). RATE is not spread.
* **SPREAD CV** scales SPREAD at once: 5 V = the knob as it is, 0 V = no spread.
  It can be modulated at audio rate.
* **Modulation dissemination:** with a CV patched into RISE, FALL, STRENGTH, RATE
  or OSC, that parameter is no longer spread. Instead each channel reads the CV at
  the moment it fires and keeps that value until it fires again. A slow LFO into
  FALL in Round mode gives every note its own decay.

## 7. Submixing

Hold **CYCLE + MODE** for 1 s. Both bolts flash three times: green = submixing on,
red = off (default). With submixing on, each patched output also carries the sum
of the unpatched channels to its left (up to the previous patched output). Patch
only output 8 to hear all eight channels on one cable. Sums above the ±10 V range
fold back in unipolar mode and are soft-clipped in bipolar mode.

## 8. INDEX output

0.5 V per channel of the last channel that fired (channel 1 = 0.5 V, channel 8 =
4 V). It returns to 0 V when that channel's function ends. Refiring the same
channel drops it to 0 V for 1 ms so another module sees a new index. When several
channels fire at once they are sent one after the other, 5 ms apart, and the last
one stays.

## 9. Lights

| Window | Light |
|---|---|
| SPAN | Mode: white, bright white (ready for an index), yellow / lime, blue, magenta |
| CYCLE bolt | Purple (Cycle ALL) or pink (Follow the Leader) while cycling |
| MODE bolt | Orange in bipolar mode |
| Both bolts | Three flashes when submixing changes: green on, red off |
| Channels 1 … 8 | Green positive / red negative output (brightness follows the voltage), white cursor, orange held, blue spread |

When the module is added or the patch loads, the MODE bolt and channels 2, 3, 4,
7 and 8 flash red for 0.6 s, like the hardware's start-up.

## 10. Menu

Right-click the module:

* **Span mode** and **Cycle mode:** the same as the buttons.
* **Bipolar oscillation** and **Submixing:** the same as the button holds.
* **Output 8: polyphonic:** output 8 carries all eight channels as one polyphonic
  cable (channel 1 = poly channel 1, and so on).

All modes, the cycle button and the Round cursor are saved with the patch.

## 11. Ranges

| | |
|---|---|
| Rise / Fall | 1 ms to 20 s on the knob |
| Rate | 0.25 Hz to 4 kHz (bipolar: 2 octaves faster), 1 V/oct |
| Outputs | −9 V to +9 V per channel (more with Strength DC or submixing; ±10 V limit on sums) |
| INDEX | 0.5 V per channel |
| Trigger inputs | Rising edge above 1 V |
| CPU | About 0.35 % of one core at 48 kHz with all eight channels oscillating |
