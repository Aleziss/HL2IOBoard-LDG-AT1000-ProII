# HL2IOBoard-LDG-AT1000-ProII

LDG AT-1000 Pro II and Icom AH-4 compatible antenna tuner support for Hermes Lite 2 IO Board v1.6.

> ⚠️ **Updating from v1.4 or earlier:** since v1.5, Out7 is used for the driver amplifier sequencer. If you used the optional J4 pin 7 → J8 pin 5 wire to control ALT RX from Thetis, **remove it** and use the physical switch on J8 In5 instead. No wiring change between v1.5 and v1.6.

## Table of Contents

* [Description](#description)
* TUNER Section

  * [Important Notes](#important-notes)
  * [Hardware Requirements](#hardware-requirements)
  * [Wiring](#wiring-tuner-and-amplifier)
  * [Wiring Example (VA2CST)](#io-board-wiring-example-va2cst)
  * [How It Works](#how-it-works)
  * [Amplifier Control](#amplifier-control)
  * [Amplifier Safety - TX Timing](#amplifier-safety---tx-timing)
  * [Installation](#installation)
  * [Quick Install](#quick-install-no-compilation-required)
  * [Thetis Operation and Settings](#thetis-operation-and-settings)
  * [Error Codes](#error-codes)
  * [Known Limitations](#known-limitations)

    * [Thetis fix and mods](#thetis-modifications)
* BCD Band Decoder Section

  * [Decoder Behavior](#bcd-decoder-behavior)
  * [Output Logic Table](#bcd-output-logic-table)
  * [Wiring](#wiring-bcd)
* ALT RX Section

  * [RF Input Modes Explained](#rf-input-modes-explained)
  * [RF Input Mode Switch](#rf-input-mode-switch)
  * [Wiring](#wiring-rf-input)
* [Credits](#credits)

## Description

This firmware adds support for the **LDG AT-1000 Pro II** automatic antenna tuner to the [Hermes Lite 2 IO Board](https://github.com/jimahlstrom/HL2IOBoard) designed by Jim Ahlstrom, N2ADR.
It enables control between the Hermes Lite 2 and the tuner radio port for automated tuning cycles.
Since v1.6, the same firmware uses the timing of a real Icom radio, so it is designed to work with both the LDG and the Icom AH-4 (AH-4 not tested yet, see [How It Works](#how-it-works)).

**Key Features:**

* **LDG Integration:** Control of the LDG AT-1000 Pro II via the Icom AH-4 protocol, with the same timing as an Icom radio (Requires tuner firmware V1.7).

  * Designed to work with any tuner made for the Icom AH-4 radio interface: since v1.6, the firmware uses the same START/KEY timing as an Icom radio (measured on an IC-7300)
  * Reported working:
    * LDG AT-1000 Pro II (tested by VA2CST)
    * LDG AT-100 Pro II (user report)
    * N7DDC ATU-100 (user report)
  * Not tested yet: Icom AH-4, LDG AT-200 Pro II and AT-600 Pro II
  * Check the power range required by your tuner, and the START/KEY pull-ups (see [Wiring](#wiring-tuner-and-amplifier))
* **Icom AH-4 (v1.6):** Same firmware, no setting to change. Designed from the AH-4 documentation and IC-7300 measurements, **not tested yet with a real AH-4**.
* **Amplifier Control:** Integrated interlock logic on J6 Out5 to protect both the tuner and the amplifier during tuning.
* **Amplifier Sequencer (v1.5):** Keys the final amplifier (J6 Out5) before the driver amplifier (J6 Out7) on TX, and releases them in reverse order on RX.
* **Band Voltage:** Supports Yaesu FT-817 analog band voltage on J4 Out8.
* **BCD Band Decoder:** 4-bit Yaesu-standard BCD output on J6/J4 Out1-4.
* **RF Input Mode Control:** Option for a dedicated receive antenna on ALT RX SMA connector J9 with adaptive predistortion sampling on PURE SMA connector J10.

This code is based on the original `n2adr_basic` firmware by Jim Ahlstrom N2ADR.
BCD band decoding logic inspired by Dalton Williams (W5EIM) is used with original N2ADR logic control.
Only `main.c` and `icom_ah4.c` have been modified.

## Updates

### 🆕 (December 3rd 2026): v1.6 One tuner sequence for the LDG and the Icom AH-4

* `icom_ah4.c` rewritten with the timing measured on an Icom IC-7300 driving the LDG AT-1000 Pro II

  * START is held for a fixed **560 ms** (was 600 ms), then released; RF is requested as soon as the tuner pulls KEY low
  * the LDG pulls KEY low just after START is released, an AH-4 already pulled it low during START: both are handled by the same code, without detection
* safety timeout raised from 20 s to **30 s** (a failed LDG tune was measured at about 21.5 s)
* new error code **0xFC**: tuning failed, error pulse received from an AH-4 (the LDG never sends it)
* bypass command (value 2, 70 ms START pulse) restored from the N2ADR code (Thetis does not send it today)
* only the values Thetis accepts are written to the tuner register (0, 1, 0xEE, 0xF0 and higher), see [Error Codes](#error-codes)
* wiring table: corrected GPIO names for Out7 (`GPIO09_Out7`) and Out8 (`GPIO08_Out8`)
* tested with the LDG AT-1000 Pro II, Thetis v2.10.3.14 by MI0BOT and the [modified Thetis](#thetis-modifications), amplifier sequencer included
* `main.c`: comments only, no code change
* documentation: new step-by-step [wiring example with Dupont jumpers](#method-a---dupont-jumpers-no-soldered-wire) (no wire soldered under the PCB). Same pins and same signals as v1.5, the soldered method is still documented

### (November 30th 2026): v1.5 Amplifier Sequencer

> ⚠️ **Breaking change:** Out7 is no longer available for ALT RX control from Thetis. See the warning at the top of this page.

* added an amplifier sequencer: final amplifier on J6 Out5, driver amplifier on J6 Out7

  * on TX, the final amplifier is keyed first and the driver 10 ms later
  * on RX, the driver is released first and the final amplifier 10 ms later
* added [Amplifier Safety - TX Timing](#amplifier-safety---tx-timing) section with scope measurements
* removed the optional ALT RX control from Thetis via Out7 (the physical switch on J8 In5 is still available)
* DB9 wiring example: driver amplifier KEY added on pin 4, existing pins unchanged
* Thetis RF timeout during CTRL+TUN (Issue #127) is fixed in Thetis v2.10.3.15 by MI0BOT
* only `main.c` was modified, `icom_ah4.c` is unchanged from v1.4

### (May 28th 2026): Timeout and Thetis mods

* modification to timeout from 15s to 20s on icom_ah4.c

  * publish new updated files to repo
* added [Thetis fix and mods](#thetis-modifications)
* updated picture for wiring example
* modified some paraghaphs in this documentation

### (April 26th 2026): RF Input Mode Control

This new feature allows you to install a SPDT switch on J8 In5 to select between

* normal HL2 RX on ANT input with Pure Signal feedback on J10 (Mode 0) or
* dedicated receive antenna on ALT RX J9 with Pure Signal feedback on J10 (Mode 2).

You can [view information here](#rf-input-mode-switch).

### Update (April 22nd 2026): BCD Band Decoder

This feature allows the IO Board to drive

* external Low Pass Filters (LPF) for Solid State Power Amplifiers (SSPA)
* band change control on amplifiers
* automatic antenna switches based on band changes.
* **Standard Yaesu BCD Output:** Outputs 4-bit band data on **J6/J4 Out1-4**.

You can [view table information](#bcd-output-logic-table).

---

## 🔧 LDG AT-1000 Pro II Tuner

## Important Notes

* The LDG AT-1000 Pro II pulls KEY low only after START is released, like with a real Icom radio (the AH-4 pulls it low earlier, during START). Since v1.6, the firmware follows the Icom radio timing, which works with both
* Tested with Thetis v2.10.3.12, .13 and .14 for Hermes Lite 2 by MI0BOT (Reid), known issues documented below (v1.6 tested with v2.10.3.14 and the modified Thetis)
* The HL2 alone (5W max) won't provide enough power for the LDG AT-1000 PRO II
* An external amplifier is required for the AT-1000 PRO II, 10-25 watts for effective tuning
* AT-1000 PRO II with firmware V1.8 has disabled the METER and RADIO interface ports for safety reasons
so this code won't work with your tuner if it uses that version.

## Hardware Requirements

* Hermes Lite 2 with IO Board
* LDG AT-1000 Pro II (firmware V1.7 or compatible)
* Pull-up for the KEY line: P3 (4.7k to 5V) connected to J8 pin 2, with Dupont jumpers or a soldered wire (see [Wiring Example](#io-board-wiring-example-va2cst))
* External 12V power supply for the LDG (DO NOT use IO Board 12V switched line)

## Wiring Tuner and Amplifier

|Signal|IO Board Pin|Function|
|-|-|-|
|**START (Tuner)**|J6 pin 6 (GPIO22_Out6)|Start line to LDG (low-side switch)|
|**KEY (Tuner)**|J8 pin 2 (GPIO18_In2)|Key line from LDG (4.7K pull-up to P3)|
|**Final Amplifier KEY**|J6 pin 5 (GPIO10_Out5)|Final amplifier interlock and sequencer (Out5)|
|**Driver Amplifier KEY**|J6 pin 7 (GPIO09_Out7)|Driver amplifier sequencer (Out7), optional|
|**GND**|G1, G2 or G3|Shared Ground|

⚠️ **WARNING: Inductive loads on J6 Out5 and Out7**
If your amplifier uses relay coils on the KEY/PTT line, you MUST place a flyback diode
across the relay coil to protect the IO Board low-side switch (TBD62381).
A 1N4148 or 1N4001 diode across the relay coil is sufficient.
See [IO Board documentation](https://github.com/jimahlstrom/HL2IOBoard#design-of-the-io-board-hardware) for details.

⚠️ **WARNING: DO NOT connect START to J4 pin 6** — as per the original code instructed,
J4 is an active 5V output that will block the LDG tuner. Use J6 pin 6 (low-side switch) only.
J4 is 0V at rest, which an Icom tuner sees as START active: the LDG behaves as if its TUNE button were held down. This also applies to the Icom AH-4.

**Icom AH-4 (not tested):** an Icom radio pulls START to ground to assert it; the line is pulled up at rest (inside the radio according to the K9EQ document). J6 pin 6 only switches to ground and has no pull-up: an external pull-up on START may be needed for the AH-4. Check the START line level before connecting.

⚠️ **WARNING: DO NOT power the LDG tuner from the IO Board 12V switched line** — use an
external 12V power supply only.

## How It Works

Since v1.6, the Pico uses the same timing as a real Icom radio (measured on an IC-7300 driving the LDG AT-1000 Pro II):

1. Thetis sends tune request via CTRL+TUN
2. Pico checks that KEY is high (0xFA if not)
3. Pico asserts START for a fixed 560ms then releases it
4. The tuner pulls KEY low to ask for RF:
   * LDG: about 10 ms **after** START is released
   * Icom AH-4: already **during** START, so KEY is low as soon as START is released
5. Pico requests RF from Thetis (0xEE) - LDG: 10-25 watts, AH-4: 5-15 watts, common range: 10-15 watts
6. The tuner tunes the antenna and pulls KEY high when complete
7. Pico stops RF transmission, then checks for 60 ms if an AH-4 sends its error pulse (0xFC)

The N2ADR original code waits for KEY **while** START is still active, as the text of the AH-4 documentation describes. The LDG never pulls KEY low during START, which is why the original code does not work with it.

> [!NOTE]
> The Icom AH-4 support is designed from the [AH-4 documentation by K9EQ](https://hamoperator.com/HF/AH-4_Design_and_Operation.pdf) and from the IC-7300 measurements, but it has **not been tested with a real AH-4**. Reports are welcome.

## Important Behavior Notes

### Tuning Success vs Error Detection

The LDG AT-1000 Pro II does not send an error code on the KEY line when tuning fails.
The IO Board cannot distinguish between a successful tune and a failed tune - in both cases
KEY returns high and the IO Board stops RF transmission (returns 0x00).
If tuning fails (insufficient RF, antenna too far out of range, etc.), the LDG will simply
abort and return to its previous state without any error indication to the IO Board.
Only the LDG front panel LEDs show the failure. A failed tune was measured at about 21.5 s.

The Icom AH-4 sends an error pulse on KEY when tuning fails: the firmware reports it as 0xFC.

## Amplifier Control

Out5 (J6 pin 5) controls the final amplifier and Out7 (J6 pin 7) controls an optional driver amplifier:

* **Amplifier Interlock:** Automatically bypasses your final amplifier during LDG tuning.
* **Safety Feature:** The final amplifier remains bypassed after tuning until HL2 returns to RX mode once. This prevents "hot-switching" and protects your tuner's relays.
* **Sequencer (v1.5):** Keys and releases both amplifiers in the proper order. See [Amplifier Safety - TX Timing](#amplifier-safety---tx-timing).
* **TX normal** → Out5 HIGH (final amplifier active), then Out7 HIGH 10 ms later (driver active)
* **RX** → Out7 LOW, then Out5 LOW 10 ms later (both amplifiers bypassed)
* **During tuning** → Out5 LOW (final amplifier bypassed), Out7 HIGH (driver active, provides 10-25 W to the LDG)

## Amplifier Safety - TX Timing

> [!IMPORTANT]
> **Do not rely on software latency to protect your amplifier relays.**
> Set Thetis **RF Delay** according to the relay switching time of **your** final amplifier, and verify it with an oscilloscope if possible.

### Why it matters

Most amplifiers switch between RX and TX with relays. Many of them, especially the vacuum relays used in tube amplifiers, are rated for **no-load switching**: they must be fully closed before RF arrives, and must never open while RF is present ("hot switching"). Hot switching burns the relay contacts.

With two amplifiers in series (driver → final), the **final amplifier must be keyed first**, then the driver. On return to RX, the driver must be released first, then the final amplifier.

### Amplifier Sequencer (v1.5)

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

### Safety Rules

> [!WARNING]
> **T1 must always be shorter than Thetis RF Delay.**
> T1 = 10 ms with a RF Delay of 30 ms respects this rule. If you increase `DRIVER_KEY_DELAY_MS` or decrease the RF Delay, check it again.

* **RX → TX:** RF Delay must be longer than the relay time of the final amplifier, **and** longer than T1 + the relay time of the driver amplifier.
* **TX → RX:** the HL2 RF stops before EXTTR is released (Thetis MOX Delay), then the driver is released, and the final amplifier is released last.
* Check the relay times in your amplifiers manuals, adapt the RF Delay to **your** station, and verify with an oscilloscope if possible.

### Connecting Your Amplifiers

* **Driver + final amplifier:** driver KEY on J6 Out7, final amplifier KEY on J6 Out5.
* **One amplifier only:** amplifier KEY on J6 Out5. Out7 stays unused.
* **No amplifier:** nothing to connect.
* ⚠️ **Amplifier connected directly to the HL2 EXTTR RCA jack:** it is **not** protected by the sequencer. It still works as in v1.4, but without sequencing. Move its KEY line to J6 Out7 (driver) to use the sequencer.

### During LDG Automatic Tuning (CTRL+TUN)

* **Final amplifier (Out5):** bypassed during the whole tuning cycle and until the HL2 returns to RX (unchanged from v1.4).
* **Driver amplifier (Out7):** active, it provides the 10-25 W required by the LDG (the HL2 alone gives about 5 W).
* T1 has no effect on tuning: the HL2 RF only arrives after Thetis RF Delay, so the driver is already keyed. The LDG waits about 1.2 s for RF after pulling KEY low.
* If T1 were longer than RF Delay, the RF would reach a driver not yet keyed and the LDG would only receive the ~5 W of the HL2.
* The sequencer does not change the tuner START/KEY logic (`icom_ah4.c`).

### Recommended Thetis Settings

* **Setup → General → Options → HL2 Options:** leave **Pin Control unchecked**. When Pin Control is checked, Thetis writes directly to Out1-Out8. The firmware takes control back within 1 ms, but it is better to avoid the conflict with the sequencer, the BCD decoder and the LDG START line.
* **Setup → General → Options → Options-1:** set **RF Delay** according to your final amplifier relay time, and always longer than T1 (10 ms).

### Measurements (VA2CST example)

> [!NOTE]
> These measurements are an **example** of one station, not a guarantee. Your latency depends on your settings and software.

**Equipment:** OWON HDS272S oscilloscope, probes 10X.
Measurements are taken on **J4**: it is driven by the same GPIOs as J6 (same timing within a few microseconds), but it is a real 5V output (0V idle, +5V active), so it can be probed without any amplifier connected.

**Sequencer** (CH1 [YEL] = J4 pin 5 final amplifier, CH2 [BLU] = J4 pin 7 driver amplifier, 1 ms/div):


<p align="center">
  <img src="./assets/20261130_160038_rx_tx.jpg" width="640"><br>
  <em>RX → TX: Final amplifier keyed (yellow) → Driver amplifier keyed (blue) 10ms after</em>
</p>


<p align="center">
  <img src="./assets/20261130_160231_tx_rx.jpg" width="640"><br>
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
  <img src="./assets/20261130_172444_tx_rf.jpg" width="640"><br>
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

### Note: High SWR and the Amplifier Output Relay

Keeping the reflected power under your amplifier limit protects the tube and the output network, **not necessarily the output relay**.
The output (antenna) relay is after the matching network: it sees the antenna and feed line impedance directly. Depending on the band and the coax length, it can sit at a current maximum of the standing wave.
Worst case current: **I ≈ √(P delivered × SWR ÷ 50)**. For example, about 1100 W delivered at 3:1 gives about 8 A, which can exceed the current rating of some vacuum relays on the higher bands.
The amplifier does not measure the relay current, so no protection will trip.

✅ Recommended: respect **both** the reflected power limit **and** the SWR range guaranteed by your amplifier manufacturer (often 3:1). Beyond that, let an external tuner rated for your power do the matching.

## Installation

1. Download and install the [Hermes Lite 2 IO Board](https://github.com/jimahlstrom/HL2IOBoard)
project from Jim N2ADR
2. Replace `n2adr_basic/main.c` with the `main.c` from this repository
3. Replace `n2adr_lib/icom_ah4.c` with the `icom_ah4.c` from this repository
4. Recompile the project and uplaod `main.uf2` from `n2adr_basic/build` to the Pico drive

## Quick Install (no compilation required)

1. Power off the HL2
2. Hold BOOTSEL button on Pico and connect USB cable to PC
3. Copy `main.uf2` from this repository to the Pico drive
4. Disconnect USB and power on the HL2

## Thetis Operation and Settings

* Use **CTRL+TUN** to start automatic tuning
* For power level, use **Setup → Transmit → Tune → Use Fixed Drive**
* Set fixed drive to achieve 10-25 watts output
* Note: "Use Tune Slider" with CTRL+TUN may use full drive power (known issue)
* Leave **Pin Control unchecked** in HL2 Options and set **RF Delay** for your amplifier, see [Recommended Thetis Settings](#recommended-thetis-settings)

### Thetis Power Settings

Set value of "Use Fixed Drive" to achieve 10-25 watts output with CTRL+TUN for reliable LDG AT-1000 Pro II tuning in Setup → Transmit.

⚠️ v2.10.3.13/.14: If "Use Tune Slider" is selected while CTRL+TUN, it will now use "Use Fixed Drive" value instead of full power.

* If you use TUN only, "Use Tune Slider" level will be use.

❌ v2.10.3.12 : If "Use Tune Slider" is selected with CTRL+TUN, **it will use full drive power (0dB)**.

✅ Recommended: Select and use "Use Fixed Drive" value only.

## Error Codes

|Code|Description|
|-|-|
|0x00|Success|
|0xFA|KEY not high at start - check wiring and pull-up resistor, or a tune was started from the LDG front panel|
|0xFB|Timeout - KEY never went low after START released|
|0xFC|Tuning failed - error pulse received from the AH-4 (never sent by the LDG)|
|0xFD|Safety timeout - tuning exceeded 30 seconds|

* Thetis only accepts 0, 1, 0xEE and 0xF0 and higher in the tuner register. Any other value makes Thetis cancel the tune, so the firmware never writes progress values.
* Thetis shows error codes as "I/O Board: Auto Tune Fault Code 0x..".
* Thetis has its own tuning timeout (about 20 s in v2.10.3.15 and in the modified Thetis, about 8 s in v2.10.3.14 and earlier): Thetis usually stops a failed LDG tune before the firmware 30 s timeout.
* Thetis has no tuner bypass command: the bypass command (value 2) is in the firmware but is not used by Thetis today.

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

### IO board wiring example (VA2CST)

Two methods are shown below. They use **the same pins and the same signals**, only the way the KEY pull-up is wired changes:

* **Method A - Dupont jumpers:** pin headers and Dupont jumpers only, no wire soldered under the PCB (v1.6 documentation)
* **Method B - soldered wire:** the original method, with a short wire soldered from P3 to J8 pin 2

These are examples of one station: the wire colors and the DB9 pin order are a choice, not a requirement.

#### Method A - Dupont jumpers (no soldered wire)

The P3 pull-up is a single pad, but the KEY line needs it on two pins: J8 pin 2 (input to the Pico) and J7 pin 2 (DB9, from the tuner).
The perfboard mounting header J2 and its test points are used to distribute it. According to the [N2ADR schematic](https://github.com/jimahlstrom/HL2IOBoard/tree/main/KiCad):

* **T2 is connected to J2 pin 1** and **T6 is connected to J2 pin 2**
* these are prototyping pads only: they are not connected to anything else on the IO Board

<p align="center">
  <img src="./assets/00-j2-t6-t2.png" width="480"><br>
  <em>N2ADR schematic: J2 perfboard header, T2 = J2 pin 1, T6 = J2 pin 2</em>
</p>

A Y Dupont jumper (two jumpers joined with heat shrink tubing) brings P3 to T2 and T6.
J2 pin 1 and J2 pin 2 then both carry the pull-up, and each one feeds one end of the KEY line:

```
+5V ─ R30 4.7k ─ P3 ──Y──┬── T6 = J2 pin 2 ──► J7 pin 2 (DB9 pin 2) ──► KEY from the tuner
                         └── T2 = J2 pin 1 ──► J8 pin 2 (In2 / GPIO18) ──► Pico
```

Everything on this drawing is **one single electrical node: the KEY line** with its 4.7k pull-up.
J2 pin 1 and J2 pin 2 are interchangeable: in the final assembly picture (10), the two yellow wires are swapped compared to the table, and it works the same.

> [!NOTE]
> The pads of the IO Board are small: inserting pin headers into P3, T2, T6, J2 and G1 is a very tight fit, but it works.
> Check the continuity with an ohmmeter after assembly: P3, T2, T6, J2 pins 1-2, J8 pin 2 and J7 pin 2 must all be connected together.

|Step|Wire|From|To|Signal|
|-|-|-|-|-|
|1|Black|G1 (GND)|J7 pin 5 (DB9 pin 5)|Shared ground for tuner and amplifiers|
|2|Red/brown Y|P3 (4.7k pull-up to 5V)|T2 **and** T6|Distributes the KEY pull-up|
|3|Yellow|J2 pin 1 (= T2)|J8 pin 2 (In2 / GPIO18)|KEY to the Pico input|
|4|Yellow|J2 pin 2 (= T6)|J7 pin 2 (DB9 pin 2)|KEY from the tuner|
|5|Blue|J6 pin 6 (Out6)|J7 pin 3 (DB9 pin 3)|START to the tuner|
|6|Orange|J6 pin 7 (Out7)|J7 pin 4 (DB9 pin 4)|Driver amplifier KEY (v1.5)|
|7|Green|J6 pin 5 (Out5)|J7 pin 7 (DB9 pin 7)|Final amplifier KEY|

**Step by step, one wire at a time:**

<p align="center">
  <img src="./assets/1-20261203_141230.jpg" width="640"><br>
  <em>1. IO Board with pin headers installed, and the Dupont jumpers ready (Y red/brown, two yellow, blue, orange, green)</em>
</p>

<p align="center">
  <img src="./assets/2-20261203_141302.jpg" width="640"><br>
  <em>2. Step 1 - Black: G1 (GND) → J7 pin 5 (DB9)</em>
</p>

<p align="center">
  <img src="./assets/3-20261203_141341.jpg" width="640"><br>
  <em>3. Step 2 - Red/brown Y: P3 → T2 and T6</em>
</p>

<p align="center">
  <img src="./assets/4-20261203_141518.jpg" width="640"><br>
  <em>4. Step 3 - Yellow: J2 pin 1 → J8 pin 2 (KEY to the Pico)</em>
</p>

<p align="center">
  <img src="./assets/5-20261203_141659.jpg" width="640"><br>
  <em>5. Step 4 - Yellow: J2 pin 2 → J7 pin 2 (KEY from the tuner, DB9)</em>
</p>

<p align="center">
  <img src="./assets/6-20261203_142040.jpg" width="640"><br>
  <em>6. Step 5 - Blue: J6 pin 6 → J7 pin 3 (START to the tuner)</em>
</p>

<p align="center">
  <img src="./assets/7-20261203_142244.jpg" width="640"><br>
  <em>7. Step 6 - Orange: J6 pin 7 → J7 pin 4 (driver amplifier KEY)</em>
</p>

<p align="center">
  <img src="./assets/8-20261203_142407.jpg" width="640"><br>
  <em>8. Step 7 - Green: J6 pin 5 → J7 pin 7 (final amplifier KEY)</em>
</p>

<p align="center">
  <img src="./assets/9-20261203_142916.jpg" width="640"><br>
  <em>9. All wires in place</em>
</p>

<p align="center">
  <img src="./assets/10-20261203_143250.jpg" width="640"><br>
  <em>10. IO Board installed in the HL2 enclosure (the two yellow wires on J2 are swapped here, see the note above: no difference)</em>
</p>

<p align="center">
  <img src="./assets/11-20261203_143443.jpg" width="480"><br>
  <em>11. Final assembly: DB9 connector on the front panel</em>
</p>

#### Method B - soldered wire (original)

![](./assets/20261130_162309s.jpg)

Using 2.54mm male and female pin headers, with a short wire soldered from P3 to J8 pin 2 (see [Pull-Up resistor connection](#pull-up-resistor-connection)):

* Yellow wire - J8 pin 2 (KEY line) with pull up resistor to 4.7k 5V (P3) → J7 pin 2 (DB9)
* Blue wire - J6 pin 6 (START line) → J7 pin 3 (DB9)
* Green wire - J6 pin 5 (final amplifier KEY) → J7 pin 7 (DB9)
* Black wire - G1 (GND) → J7 pin 5 (DB9), GND shared for tuner and amplifiers on DB9 connector
* Orange wire - J6 pin 7 (driver amplifier KEY) → J7 pin 4 (DB9) - added in v1.5

#### DB9 pin order (both methods)

For J7 (DB9) you can chose whatever pin number order you like for your project.
On my end, I kept the RS232 pins numbers (even though it is NOT a serial communication port) being:

* pin2 KEY line (RXD receiving from the LDG tuner)
* pin3 START line (TXD sending to the LDG tuner)
* pin4 Driver amplifier KEY (DTR Data Terminal Ready to the driver amp) - added in v1.5
* pin5 GND
* pin7 Amplifier KEY (RTS Request To Send to the final amp)

⚠️ **WARNING:** Do not connect this DB9 to a PC COM port or USB-serial adapter: RS-232 levels (±12 V) can damage the IO Board.

The pins used in v1.4 are unchanged. If you update the firmware with a single amplifier, it stays on pin 7 and nothing needs to change.
If your pre-drive amplifier is still on the HL2 EXTTR jack, it works as before but is not sequenced: move its KEY line to pin 4 (J6 pin 7) to use the sequencer.
Pin numbers do not follow the keying order (pin 7 is keyed before pin 4): pins are identified by their function.

### Pull-Up resistor connection

**Note:** The IO Board already has 4.7K ohm pull-up resistors on P3 and P4 (to +5V).
Simply connect P3 or P4 to J8 pin 2 with a short wire instead of adding an external resistor.
The pictures below show the soldered wire of [Method B](#method-b---soldered-wire-original). For a version without soldering, see [Method A](#method-a---dupont-jumpers-no-soldered-wire).
If you also use the [RF Input Mode Switch](#rf-input-mode-switch), P4 is used by the switch: keep P3 for the KEY line.

![](./assets/P3_PU_J8_2.png)

![](./assets/20260424_014728.jpg)

### YouTube Video Demonstration

You can see [HERE](https://youtu.be/ttHCVzRcAcU) a crude video demonstration of the system working.

> [!NOTE]
> In the video, you can see a pullup resistor being used on 3V2, that was during testing, you can use P3 instead for J8 in2 5V pullup already integrated to the io board.

## Known Limitations

### Thetis-HL2 RF Timeout (v2.10.3.12, .13 and .14)

Thetis seems to stop RF transmission after approximately 7-8 seconds during CTRL+TUN,
regardless of the tuning state. This may prevent successful tuning if the LDG
requires more time to complete the tuning sequence.

**Status:** Fixed by MI0BOT (Reid) in Thetis v2.10.3.15 - Issue #127
https://github.com/mi0bot/OpenHPSDR-Thetis/issues/127

**Workaround for v2.10.3.14 and earlier:** upgrade to v2.10.3.15, or use the [modified Thetis](#thetis-modifications).

**Manual Workaround (v2.10.3.14 and earlier):** For tuning requiring >7s

1. Manually bypass final amplifier connected on J6 Out5
2. Hit TUN on Thetis, this should provide 10-25W for unlimited time
3. Hold "TUNE" on LDG tuner between >500ms and <2.5s, tuner will start up to 15s
4. Once tune achieve, turn off TUN on Thetis software and reengage final amplifier on J6 Out5

### LDG TUNE button cannot trigger Thetis RF transmission

* The LDG AT-1000 Pro II TUNE button (held >500ms) pulls KEY low to request RF, identical to the sequence initiated by CTRL+TUN in Thetis.
* The Pico can detect KEY going LOW and can trigger the full tuning sequence including START (Out6), but Thetis will not transmit RF unless it has itself initiated the tuning request via CTRL+TUN.
* Writing 0xEE directly to REG_ANTENNA_TUNER from the Pico does not trigger RF transmission in Thetis.
* Writing 1 to REG_ANTENNA_TUNER from the Pico and letting the full sequence run (START 600ms, KEY LOW, 0xEE) also does not trigger RF transmission in Thetis.
* Conclusion: Thetis internally verifies that it initiated the tuning request before responding to 0xEE. This behavior cannot be changed from the Pico firmware side and would require a modification to Thetis.
* This is still the case in Thetis v2.10.3.15: the [modified Thetis](#thetis-modifications) is required for the hardware TUNE button.

### Thetis Modifications

I have been able to modifiy Thetis to support the following:

* Extended ATU timeout (~20 seconds instead of ~8 seconds), *now also fixed by MI0BOT in v2.10.3.15*
* Hardware TUNE button support (without requiring CTRL+TUN in Thetis), *still not available in v2.10.3.15*

The modified Thetis is based on Thetis v2.10.3.14 by MI0BOT.

To resolve these limitations, a modified `Thetis.exe` binary,
the modified `console.cs` source file, and recompilation
instructions are available at:
[**OpenHPSDR-Thetis-HL2-Mods**](https://github.com/Aleziss/OpenHPSDR-Thetis-HL2-Mods)

> [!NOTE]
> Without these Thetis modifications, the hardware TUNE button 
> will not work. With v2.10.3.14 and earlier, tuning sequences may also be cut short prematurely.

### LDG AT-1000 Pro II Firmware Compatibility

> [!IMPORTANT]
> This code requires LDG firmware version 1.7.
> LDG firmware version 1.8 disabled the METER and RADIO interface ports for safety reasons,
> but LDG has since released firmware V1.7 which restores these ports.

**Current firmware is V1.7** - if you have V1.8 installed, contact LDG to downgrade
to V1.7 to restore radio port functionality.

---

## 📡 BCD Band Decoder

### BCD Decoder Behavior

* The BCD outputs follow the **band selection or vfo changes** at all times (RX and TX) and remain active until the band/frequency changes.
* To activate BCD outputs on **TX only**, uncomment the `else if (is_rx)` block in the firmware and recompile the code.
* The BCD outputs are updated on every VFO or band change sent by Thetis via I2C.
* **Known limitation:** If the HL2 is power cycled while Thetis remains open and connected, a VFO touch or band change in Thetis is required to resync the BCD decoder after reconnection.

### BCD Output Logic Table

This table shows the state of **Out 1-4** (available on both J4 & J6) for each band.

|Band|BCD Code (DCBA)|Out 1 (D)|Out 2 (C)|Out 3 (B)|Out 4 (A)|
|-|:-:|:-:|:-:|:-:|:-:|
|**160m**|0001|0|0|0|**1**|
|**80m**|0010|0|0|**1**|0|
|**40m/60m**|0011|0|0|**1**|**1**|
|**30m**|0100|0|**1**|0|0|
|**20m**|0101|0|**1**|0|**1**|
|**17m**|0110|0|**1**|**1**|0|
|**15m**|0111|0|**1**|**1**|**1**|
|**12m**|1000|**1**|0|0|0|
|**10m**|1001|**1**|0|0|**1**|
|**6m** (not on HL2)|1010|**1**|0|**1**|0|

### Wiring BCD

|Signal|IO Board Pin|Function|
|-|-|-|
|**BCD Data A**|J4/J6 pin 4 (GPIO11_Out4)|Yaesu BCD Bit 0 (LSB)|
|**BCD Data B**|J4/J6 pin 3 (GPIO20_Out3)|Yaesu BCD Bit 1|
|**BCD Data C**|J4/J6 pin 2 (GPIO19_Out2)|Yaesu BCD Bit 2|
|**BCD Data D**|J4/J6 pin 1 (GPIO16_Out1)|Yaesu BCD Bit 3 (MSB)|
|**Band Voltage**|J4 pin 8 (GPIO08_Out8)|Yaesu FT-817 Analog Band Volts|
|**GND**|G1, G2 or G3|Shared Ground|

### Pin Mapping Reference

|Signal|J4 (5V Logic)|J6 (Low-side Switch)|Pico GPIO|
|-|-|-|-|
|**Data D**|Pin 1|Pin 1|GPIO 16|
|**Data C**|Pin 2|Pin 2|GPIO 19|
|**Data B**|Pin 3|Pin 3|GPIO 20|
|**Data A**|Pin 4|Pin 4|GPIO 11|

> **Operation Logic:**
> * **Logic 1:** J4 outputs **+5V** / J6 switch is **Closed** (Path to GND).
> * **Logic 0:** J4 outputs **0V** / J6 switch is **Open**.

---

## 🔀 RF Input Mode Control (ALT RX)

### RF Input Mode Switch

A physical SPDT switch can be used to select between RF input

* mode 0 (normal HL2 RX on ANT SMA connector and
* mode 2 (ALT RX on J9 SMA).
* both mode with adaptive predistortion sampling on PURE SMA connector J10

### RF Input Modes Explained

#### Mode 0 - Normal HL2 RX (switch to GND)

This is the standard HL2 operating mode.

* The receive signal comes from the ANT SMA connector on the HL2.
* The PURE signal input on SMA connector (J10) is mixed with the receive signal for linearity correction feedback.
* The HL2 internal T/R relay K2 operates normally, switching between RX and TX automatically.

#### Mode 2 - ALT RX with Pure Signal (switch to P4)

This mode is designed for stations using a dedicated receive antenna.

* The receive signal comes from the ALT RX SMA connector (J9) on the IO Board instead of the HL2 ANT SMA connector.
* During TX, the PURE signal input on SMA connector (J10) captures a sample of the transmitted signal and passes it to the HL2 for linearity correction (IMD reduction).
* The HL2 internal T/R relay K2 is held in RX position permanently — this is by design and has been confirmed safe by Jim Ahlstrom N2ADR: the 5W TX signal is not passed to the HL2 RX chain, only negligible incidental pickup may occur.

### Wiring RF Input

|Signal|IO Board Pin|Function|
|-|-|-|
|**RF Input**|J8 pin 5 (GPIO06_In5)|Dedicated ALT RX antenna|
|**GND**|G1, G2 or G3|Shared Ground|

* Switch common (pin 1) → J8 pin 5 (In5 / GPIO06)
* Switch position 1 (pin 3) → P4 (already has R31 4.7K pullup to +5V on the IO Board)
* Switch position 2 (pin 2) → GND

![](./assets/ALT_RX_mode_0-2.png)

### Operation

* **Switch to P4** → In5 sees +5V via R31 4.7K pullup → Mode 2 active
* **Switch to GND** → In5 sees 0V → Mode 0 active

### Notes

* The 4.7K pullup resistor R31 on P4 is already populated on the IO Board — no additional resistor required
* J8 inputs are protected and accept 3.3V to 20V logic levels (per N2ADR documentation)
* This implementation is fully independent of Thetis and the HL2
* Default state follows switch position at power-up — Mode 0 when switch is to GND, Mode 2 when switch is to P4

### Optional Wiring (via Thetis) - removed in v1.5

Since v1.5, Out7 is used by the driver amplifier sequencer. Controlling the RF input mode from Thetis with a J4 Out7 → J8 In5 wire is no longer supported.

* If you used this wire, **remove it** and use the physical switch on J8 In5 instead.
* Leave **Pin Control unchecked** in Thetis HL2 Options, see [Recommended Thetis Settings](#recommended-thetis-settings).

### Summary

||Mode 0|Mode 2|
|-|-|-|
|RX input|HL2 ANT connector|ALT RX J9 (IO Board)|
|Pure Signal (J10)|Mixed with RX|TX feedback only|
|K2 T/R relay|Normal RX/TX switching|Fixed in RX position|
|Dedicated RX antenna|No|Yes|

### Implementation Notes

* Mode change is detected on every polling cycle (1ms)
* In mode 2, GPIO02_RF3 follows RX/TX state via GPIO13_EXTTR (is_rx) already available in the main loop:

  * RX : RF3 = HIGH → routes J9 ALT RX to HL2
  * TX : RF3 = LOW → routes J10 Pure Signal to HL2
* INTTR (GPIO03) is held HIGH permanently in mode 2 — K2 stays in RX position
* Only `main.c` has been modified for this feature

---

## Credits

* Original IO Board firmware by Jim Ahlstrom N2ADR - https://github.com/jimahlstrom/HL2IOBoard
* Thetis for Hermes Lite 2 by Reid Campbell MI0BOT - https://github.com/mi0bot/OpenHPSDR-Thetis
* LDG AT-1000 Pro II with amp control, amplifier sequencer, BCD band decoder and ALT RX code modifications by Claude Perreault VA2CST - 2026
* Icom AH-4 protocol details from "AH-4 Design and Operation" by Christopher M. "Chris" Petersen, K9EQ

## License

MIT License - see original project for details

