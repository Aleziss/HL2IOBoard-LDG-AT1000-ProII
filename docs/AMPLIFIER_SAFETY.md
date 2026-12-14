# Amplifier Safety - TX Timing

Background, rules and scope measurements for the amplifier sequencer (v1.5 and later). Back to the [README](../README.md#amplifiers).

> [!IMPORTANT]
> **Do not rely on software latency to protect your amplifier relays.**
> Set Thetis **RF Delay** according to the relay switching time of **your** final amplifier, and verify it with an oscilloscope if possible.

## Why it matters

Most amplifiers switch between RX and TX with relays. Many of them, especially the vacuum relays used in tube amplifiers, are rated for **no-load switching**: they must be fully closed before RF arrives, and must never open while RF is present ("hot switching"). Hot switching burns the relay contacts.

With two amplifiers in series (driver → final), the **final amplifier must be keyed first**, then the driver. On return to RX, the driver must be released first, then the final amplifier.

## Amplifier Sequencer (v1.5)

The Pico reads the HL2 EXTTR signal and keys the amplifiers itself, in the proper order.
No amplifier needs to be connected to the HL2 EXTTR RCA jack.

**RX → TX:**

1. J6 Out5 (final amplifier) is keyed immediately.
2. After **T1 = 10 ms**, J6 Out7 (driver amplifier) is keyed.
3. The HL2 RF arrives after Thetis RF Delay plus the software latency.

**TX → RX:**

1. J6 Out7 (driver amplifier) is released immediately.
2. After **T2 = 10 ms**, J6 Out5 (final amplifier) is released.
* T1 is `DRIVER_KEY_DELAY_MS` and T2 is `FINAL_RELEASE_DELAY_MS` in `main.c`.
* Timing resolution is about 1 ms (Pico main loop).
* J6 outputs are low-side switches: the amplifier KEY line is pulled to ground when active.

> [!NOTE]
> The sequencer is an **additional protection**, not the fix of a measured problem.
> With typical Thetis settings, the software latency already delays the RF by about 100 ms or more (see measurements below).
> The sequencer guarantees the keying order regardless of latency, Thetis settings or operating mode (CW, smaller buffers, other software).

## Safety Rules

> [!WARNING]
> **T1 must always be shorter than Thetis RF Delay.**
> T1 = 10 ms with a RF Delay of 30 ms respects this rule. If you increase `DRIVER_KEY_DELAY_MS` or decrease the RF Delay, check it again.

* **RX → TX:** RF Delay must be longer than the relay time of the final amplifier, **and** longer than T1 + the relay time of the driver amplifier.
* **TX → RX:** the HL2 RF stops before EXTTR is released (Thetis MOX Delay), then the driver is released, and the final amplifier is released last.
* Check the relay times in your amplifiers manuals, adapt the RF Delay to **your** station, and verify with an oscilloscope if possible.

## Connecting Your Amplifiers

* **Driver + final amplifier:** driver KEY on J6 Out7, final amplifier KEY on J6 Out5.
* **One amplifier only:** choose the output according to **who gives the tuning power** during CTRL+TUN:

  |Your tuner tunes with|Connect the amplifier KEY to|During CTRL+TUN|
  |-|-|-|
  |the HL2 power alone (about 5 W, e.g. Icom AH-4: 5-15 W)|J6 Out5|amplifier bypassed, the tuner receives only the HL2 power|
  |more than the HL2 gives (e.g. LDG AT-1000 Pro II: 10-25 W)|J6 Out7|amplifier keyed: "Use Fixed Drive" sets the power sent to the tuner|

  ⚠️ An amplifier on Out5 with a tuner that needs more than 5 W: the tuner only receives the HL2 power and the tune fails.
* ⚠️ **High-gain amplifier on Out7** (for example an LDMOS amplifier that needs only 1-3 W of drive for full power): during CTRL+TUN, the power sent to the tuner is limited **only** by "Use Fixed Drive", and even the lowest drive level may be far too strong for the tuner. Before the first CTRL+TUN, measure the power at the tuner input (dummy load and wattmeter). If it is too strong, lower the amplifier's own power setting or add an attenuator between the HL2 and the amplifier.
* **No amplifier:** nothing to connect.
* ⚠️ **Amplifier connected directly to the HL2 EXTTR RCA jack:** it is **not** protected by the sequencer. It still works as in v1.4, but without sequencing. Like Out7, it stays keyed during CTRL+TUN (same caution with a high-gain amplifier). Move its KEY line to J6 Out7 to use the sequencer.

## During LDG Automatic Tuning (CTRL+TUN)

* **Final amplifier (Out5):** bypassed during the whole tuning cycle and until the HL2 returns to RX (unchanged from v1.4).
* **Driver amplifier (Out7):** active, it provides the 10-25 W required by the LDG (the HL2 alone gives about 5 W).
* T1 has no effect on tuning: the HL2 RF only arrives after Thetis RF Delay, so the driver is already keyed. The LDG waits about 1.2 s for RF after pulling KEY low.
* If T1 were longer than RF Delay, the RF would reach a driver not yet keyed and the LDG would only receive the ~5 W of the HL2.
* The sequencer does not change the tuner START/KEY logic (`icom_ah4.c`).
* Since v1.6.1, the final amplifier is also bypassed when tuning is started with the TUNE button on the tuner front panel: the Pico sees the tuner pull KEY low before Thetis keys the RF.

## Recommended Thetis Settings

* **Setup → General → Options → HL2 Options:** leave **Pin Control unchecked**. When Pin Control is checked, Thetis writes directly to Out1-Out8. The firmware takes control back within 1 ms, but it is better to avoid the conflict with the sequencer, the BCD decoder and the LDG START line.
* **Setup → General → Options → Options-1:** set **RF Delay** according to your final amplifier relay time, and always longer than T1 (10 ms).

## Measurements (VA2CST example)

> [!NOTE]
> These measurements are an **example** of one station, not a guarantee. Your latency depends on your settings and software.

**Equipment:** OWON HDS272S oscilloscope, probes 10X.
Measurements are taken on **J4**: it is driven by the same GPIOs as J6 (same timing within a few microseconds), but it is a real 5V output (0V idle, +5V active), so it can be probed without any amplifier connected.

**Sequencer** (CH1 [YEL] = J4 pin 5 final amplifier, CH2 [BLU] = J4 pin 7 driver amplifier, 1 ms/div):


<p align="center">
  <img src="../assets/20261130_160038_rx_tx.jpg" width="640"><br>
  <em>RX → TX: Final amplifier keyed (yellow) → Driver amplifier keyed (blue) 10ms after</em>
</p>


<p align="center">
  <img src="../assets/20261130_160231_tx_rx.jpg" width="640"><br>
  <em>TX → RX: driver amplifier unkeyed (blue) → final amplifier unkeyed (yellow) 10ms after</em>
</p>


**Final amplifier keying vs RF** (HL2 at 1-5 W into a dummy load, no amplifier in the RF path; CH1 [YEL] = J4 pin 5, CH2 [BLU] = RF from ANT on AM carrier, 50ms/div):

|Mode|RF Delay|TX Filter|RX → TX: final amp keyed → RF start|TX → RX: RF end → final amp released|
|-|-|-|-|-|
|TUN|30 ms|Linear Phase 4096|≈ 140 ms|—|
|MOX AM|30 ms|Linear Phase 4096|≈ 140 ms|≈ 125 ms|
|MOX AM|10 ms|Linear Phase 4096|≈ 120 ms|≈ 125 ms|
|MOX AM|0 ms|Low Latency|≈ 100 ms|—|

<p align="center">
  <img src="../assets/20261130_172444_tx_rf.jpg" width="640"><br>
  <em>RX → TX: final amplifier keyed (yellow) → RF start (blue) ~100ms after</em>
</p>

* RF Delay only changes the **start** of the transmission, not the end.
* Most of the delay (about 100 ms) comes from Thetis buffers, the transport to the HL2 and the HL2 TX Latency, not from the RF Delay or the filter type.
* Other settings, other software or CW operation can give a much shorter latency. This is why RF Delay must be set for your amplifier, without counting on latency.
* Note: in SSB, MOX without audio gives no RF. Use AM, CW or TUN for this kind of measurement.

**VA2CST Thetis settings during these measurements:**

* Options-1: MOX Delay 30 ms, RF Delay 30 ms, PTT Delay 0
* DSP Options (SSB/AM): Buffer Size 64, Filter Size 4096, Filter Type Linear Phase (RX and TX)
* HL2 Options: TX Latency 20 ms, PTT Hang 12 ms, Pin Control unchecked

## Note: High SWR and the Amplifier Output Relay

Keeping the reflected power under your amplifier limit protects the tube and the output network, **not necessarily the output relay**.
The output (antenna) relay is after the matching network: it sees the antenna and feed line impedance directly. Depending on the band and the coax length, it can sit at a current maximum of the standing wave.
Worst case current: **I ≈ √(P delivered × SWR ÷ 50)**. For example, about 1100 W delivered at 3:1 gives about 8 A, which can exceed the current rating of some vacuum relays on the higher bands.
The amplifier does not measure the relay current, so no protection will trip.

✅ Recommended: respect **both** the reflected power limit **and** the SWR range guaranteed by your amplifier manufacturer (often 3:1). Beyond that, let an external tuner rated for your power do the matching.

## Example Setup (VA2CST)

This firmware was developed and tested with the following station setup:

HL2 (5W) → Pre-drive amplifier (~60W) → Final tube amplifier (~700W) → LDG AT-1000 Pro II → Antenna

The pre-drive amplifier is controlled by J6 Out7 on the IO Board (v1.5 sequencer).
The final tube amplifier is controlled by J6 Out5 on the IO Board.
Before v1.5, the pre-drive amplifier was keyed directly by the HL2 EXTTR RCA jack.

This setup ensures the LDG receives only 10-25 watts during automatic tuning,
protecting both the LDG tuner and the final amplifier from high SWR or over power conditions.

**Signal flow control:**

* **RX** → J6 Out5 and Out7 floating = both amplifiers in receive mode
* **TX normal (MOX)** → J6 Out5 grounded, then J6 Out7 grounded 10 ms later = both amplifiers in transmit mode, this allows full output power for normal operation
* **Tune mode (TUN)** → same sequence as MOX = both amplifiers in transmit mode, this allows to peak final amplifier at lower power
* **Automatic Tuning (CTRL+TUN)** → Out5 floating, Out7 grounded = final amplifier bypassed, pre-drive only (10-25W for LDG tuning)
* **Return to RX** → J6 Out7 floating, then J6 Out5 floating 10 ms later
