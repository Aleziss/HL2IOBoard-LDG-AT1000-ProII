# HL2IOBoard-LDG-AT1000-ProII

LDG AT-1000 Pro II and Icom AH-4 compatible antenna tuner support for Hermes Lite 2 IO Board v1.6.1.

> ⚠️ **Updating from v1.4 or earlier:** since v1.5, Out7 is used for the driver amplifier sequencer. If you used the optional J4 pin 7 → J8 pin 5 wire to control ALT RX from Thetis, **remove it** and use the physical switch on J8 In5 instead. No wiring change between v1.5 and v1.6.1.

> [!TIP]
> Sections marked **▶** are collapsed: click to open them. Everything you need to wire and use the firmware safely stays visible.

## Table of Contents

* [Description](#description)
* [What's New](#whats-new)
* 🔧 Tuner
  * [Requirements](#requirements)
  * [Wiring Tuner and Amplifier](#wiring-tuner-and-amplifier)
  * [Wiring Example (VA2CST)](#wiring-example-va2cst)
  * [Installation](#installation)
  * [Thetis Settings](#thetis-settings)
  * [Which Thetis version to use](#which-thetis-version-to-use)
  * [Error Codes](#error-codes)
  * [How It Works](#how-it-works)
* [Amplifiers](#amplifiers)
* [📡 BCD Band Decoder](#-bcd-band-decoder)
* [🔀 RF Input Mode Control (ALT RX)](#-rf-input-mode-control-alt-rx)
* [Credits](#credits)

More documentation: [CHANGELOG.md](CHANGELOG.md) (all versions) · [docs/AMPLIFIER_SAFETY.md](docs/AMPLIFIER_SAFETY.md) (sequencer, measurements, high SWR)

## Description

This firmware adds support for the **LDG AT-1000 Pro II** automatic antenna tuner to the [Hermes Lite 2 IO Board](https://github.com/jimahlstrom/HL2IOBoard) designed by Jim Ahlstrom, N2ADR.
Since v1.6, it uses the START/KEY timing of a real Icom radio (measured on an IC-7300), so it is designed to work with any tuner made for the Icom AH-4 radio interface.

**Key Features:**

* **Tuner control (Icom AH-4 protocol):** CTRL+TUN in Thetis starts an automatic tune (requires LDG firmware V1.7).
  * Reported working: LDG AT-1000 Pro II (tested by VA2CST), LDG AT-100 Pro II and N7DDC ATU-100 (user reports)
  * Not tested yet: Icom AH-4, LDG AT-200 Pro II and AT-600 Pro II
* **Amplifier interlock and sequencer:** final amplifier on J6 Out5 (bypassed during tuning), optional driver amplifier on J6 Out7, keyed and released in the proper order.
* **BCD Band Decoder:** 4-bit Yaesu-standard BCD output on J6/J4 Out1-4, and Yaesu FT-817 band voltage on J4 Out8.
* **RF Input Mode Control:** dedicated receive antenna on ALT RX (J9) with Pure Signal feedback on J10.

Based on the original `n2adr_basic` firmware by Jim Ahlstrom N2ADR. BCD band decoding logic inspired by Dalton Williams (W5EIM). Only `main.c` and `icom_ah4.c` have been modified.

## What's New

**v1.6.1 (December 14th 2026):** the final amplifier now stays bypassed when tuning is started with the TUNE button on the tuner front panel, and both amplifiers stay released while the Pico is powered by USB with the HL2 off (firmware upload).

**v1.6 (December 3rd 2026):** one tuner sequence for the LDG and the Icom AH-4 (START held 560 ms, then RF as soon as the tuner pulls KEY low), 30 s safety timeout, new error code 0xFC, step-by-step wiring guide with Dupont jumpers.
**Documentation (December 4th 2026):** Thetis v2.10.3.15 and the modified Thetis v2.10.3.15 added to [Which Thetis version to use](#which-thetis-version-to-use), README reorganized.

All versions and details: [CHANGELOG.md](CHANGELOG.md)

---

## 🔧 LDG AT-1000 Pro II Tuner

### Requirements

* Hermes Lite 2 with IO Board
* LDG AT-1000 Pro II with **firmware V1.7**
* Pull-up for the KEY line: P3 (4.7k to 5V) connected to J8 pin 2 (see [Wiring Example](#wiring-example-va2cst))
* External 12V power supply for the LDG
* An amplifier giving the tuner its tuning power: **10-25 W for the LDG** (5-15 W for an AH-4, common range 10-15 W). The HL2 alone (5 W max) is not enough for the LDG AT-1000 Pro II.

> [!IMPORTANT]
> **LDG firmware V1.8 disabled the METER and RADIO ports**: this firmware will not work with it. If your LDG has V1.8, contact LDG to downgrade to **V1.7**, which restores these ports.

### Wiring Tuner and Amplifier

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

⚠️ **WARNING: DO NOT power the LDG tuner from the IO Board 12V switched line** — use an
external 12V power supply only.

**Icom AH-4 (not tested):** an Icom radio pulls START to ground to assert it; the line is pulled up at rest (inside the radio according to the K9EQ document). J6 pin 6 only switches to ground and has no pull-up: an external pull-up on START may be needed for the AH-4. Check the START line level before connecting.

### Wiring Example (VA2CST)

The IO Board already has 4.7K pull-up resistors on **P3** and **P4** (to +5V): no external resistor is needed for KEY.
If you also use the [RF Input Mode Switch](#-rf-input-mode-control-alt-rx), P4 is used by the switch: **keep P3 for the KEY line**.

Two methods, **same pins and same signals**, only the way the KEY pull-up is wired changes. Wire colors are a choice, not a requirement.

#### Method A - Dupont jumpers (no soldered wire)

A Y Dupont jumper (two jumpers joined with heat shrink tubing) brings P3 to T2 and T6.
J2 pin 1 and J2 pin 2 then both carry the pull-up, and each one feeds one end of the KEY line:

```
+5V ─ R30 4.7k ─ P3 ──Y──┬── T6 = J2 pin 2 ──► J7 pin 2 (DB9 pin 2) ──► KEY from the tuner
                         └── T2 = J2 pin 1 ──► J8 pin 2 (In2 / GPIO18) ──► Pico
```

Everything on this drawing is **one single electrical node: the KEY line** with its 4.7k pull-up.
J2 pin 1 and J2 pin 2 are interchangeable: in the final assembly picture (10), the two yellow wires are swapped compared to the table, and it works the same.

|Step|Wire|From|To|Signal|
|-|-|-|-|-|
|1|Black|G1 (GND)|J7 pin 5 (DB9 pin 5)|Shared ground for tuner and amplifiers|
|2|Red/brown Y|P3 (4.7k pull-up to 5V)|T2 **and** T6|Distributes the KEY pull-up|
|3|Yellow|J2 pin 1 (= T2)|J8 pin 2 (In2 / GPIO18)|KEY to the Pico input|
|4|Yellow|J2 pin 2 (= T6)|J7 pin 2 (DB9 pin 2)|KEY from the tuner|
|5|Blue|J6 pin 6 (Out6)|J7 pin 3 (DB9 pin 3)|START to the tuner|
|6|Orange|J6 pin 7 (Out7)|J7 pin 4 (DB9 pin 4)|Driver amplifier KEY (v1.5)|
|7|Green|J6 pin 5 (Out5)|J7 pin 7 (DB9 pin 7)|Final amplifier KEY|

> [!NOTE]
> The pads of the IO Board are small: inserting pin headers into P3, T2, T6, J2 and G1 is a very tight fit, but it works.
> Check the continuity with an ohmmeter after assembly: P3, T2, T6, J2 pins 1-2, J8 pin 2 and J7 pin 2 must all be connected together.

<details>
<summary><b>▶ Why J2, T2 and T6? (N2ADR schematic)</b></summary>

The P3 pull-up is a single pad, but the KEY line needs it on two pins: J8 pin 2 (input to the Pico) and J7 pin 2 (DB9, from the tuner).
The perfboard mounting header J2 and its test points are used to distribute it. According to the [N2ADR schematic](https://github.com/jimahlstrom/HL2IOBoard/tree/main/KiCad):

* **T2 is connected to J2 pin 1** and **T6 is connected to J2 pin 2**
* these are prototyping pads only: they are not connected to anything else on the IO Board

<p align="center">
  <img src="./assets/00-j2-t6-t2.png" width="480"><br>
  <em>N2ADR schematic: J2 perfboard header, T2 = J2 pin 1, T6 = J2 pin 2</em>
</p>

</details>

<details>
<summary><b>▶ Step-by-step photos (11 pictures)</b></summary>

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
  <em>11. Final assembly: DB9 connector on the back panel</em>
</p>

</details>

<details>
<summary><b>▶ Method B - soldered wire (original)</b></summary>

![](./assets/20261130_162309s.jpg)

Using 2.54mm male and female pin headers, with a short wire soldered from P3 to J8 pin 2:

* Yellow wire - J8 pin 2 (KEY line) with pull up resistor to 4.7k 5V (P3) → J7 pin 2 (DB9)
* Blue wire - J6 pin 6 (START line) → J7 pin 3 (DB9)
* Green wire - J6 pin 5 (final amplifier KEY) → J7 pin 7 (DB9)
* Black wire - G1 (GND) → J7 pin 5 (DB9), GND shared for tuner and amplifiers on DB9 connector
* Orange wire - J6 pin 7 (driver amplifier KEY) → J7 pin 4 (DB9) - added in v1.5

![](./assets/P3_PU_J8_2.png)

![](./assets/20260424_014728.jpg)

</details>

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

A [video demonstration](https://youtu.be/ttHCVzRcAcU) of the system is on YouTube (early test: the pull-up on 3V2 seen in the video is replaced by P3).

### Installation

**Quick install (no compilation required):**

1. Power off the HL2
2. Hold BOOTSEL button on Pico and connect USB cable to PC
3. Copy `main.uf2` from this repository (or from the [latest release](https://github.com/Aleziss/HL2IOBoard-LDG-AT1000-ProII/releases/latest)) to the Pico drive
4. The drive disappears after a few seconds: the Pico restarted with the new firmware. Disconnect USB and power on the HL2

> [!WARNING]
> With firmware **v1.6 and earlier**, both amplifier outputs are keyed while the Pico is powered by USB with the HL2 off. Put your amplifiers in standby (or turn them off) before connecting the USB cable to update from these versions. Since v1.6.1, both amplifiers stay released until the HL2 is powered.

<details>
<summary><b>▶ Compile from source</b></summary>

1. Download and install the [Hermes Lite 2 IO Board](https://github.com/jimahlstrom/HL2IOBoard) project from Jim N2ADR
2. Replace `n2adr_basic/main.c` with the `main.c` from this repository
3. Replace `n2adr_lib/icom_ah4.c` with the `icom_ah4.c` from this repository
4. Recompile the project and upload `main.uf2` from `n2adr_basic/build` to the Pico drive

</details>

### Thetis Settings

* **CTRL+TUN** starts an automatic tune.
* **Setup → Transmit → Tune → "Use Fixed Drive"**: set it for **10-25 W at the LDG input** with CTRL+TUN.
  * CTRL+TUN always uses the "Use Fixed Drive" value, even when "Use Tune Slider" is selected (except v2.10.3.12, see the table below). TUN alone uses the "Use Tune Slider" level: both settings work side by side.
  * Example (VA2CST, v2.10.3.15): "Use Tune Slider" selected for TUN (-16.5 to 0 dB), "Use Fixed Drive" at **-10.0 dB** for about 15 W to the LDG. The value depends on your driver amplifier: measure the power at the LDG input.
* **Setup → General → Options → HL2 Options:** leave **Pin Control unchecked**. When it is checked, Thetis writes directly to Out1-Out8 and conflicts with the sequencer, the BCD decoder and the LDG START line.
* **Setup → General → Options → Options-1:** set **RF Delay** according to your final amplifier relay time, see [Amplifiers](#amplifiers).

### Which Thetis version to use

✅ **Recommended:** Thetis v2.10.3.15 by MI0BOT, or the [modified Thetis v2.10.3.15](#thetis-modifications) for the LDG TUNE button and the tuner reset / bypass.

Newest to oldest:

|Thetis version|RF stops during CTRL+TUN after|Failed LDG tune (about 21.5 s)|LDG TUNE button|Reset / bypass (SHIFT+TUN)|CAT / MIDI tuner commands|CTRL+TUN power with "Use Tune Slider" selected|
|-|-|-|-|-|-|-|
|**Modified v2.10.3.15 (VA2CST)**|about 35 s|the LDG gives up by itself (about 22 s)|✅|✅|✅ `ZZTT` / `ZZTY`|"Use Fixed Drive" value|
|v2.10.3.15 (MI0BOT)|about 20 s|stopped by Thetis (about 20 s)|❌|❌|❌|"Use Fixed Drive" value|
|Modified v2.10.3.14 (VA2CST)|about 20 s|stopped by Thetis (about 20 s)|✅|❌|❌|"Use Fixed Drive" value|
|v2.10.3.13 and .14 (MI0BOT)|about 8 s ⚠️|stopped by Thetis (about 8 s)|❌|❌|❌|"Use Fixed Drive" value|
|v2.10.3.12 (MI0BOT)|about 8 s ⚠️|stopped by Thetis (about 8 s)|❌|❌|❌|❌ **full drive power (0 dB)**: select "Use Fixed Drive"|

* **8 s timeout (v2.10.3.14 and earlier):** may cut a tune short before the LDG has finished. Fixed by MI0BOT in v2.10.3.15 ([Issue #127](https://github.com/mi0bot/OpenHPSDR-Thetis/issues/127)).
* **LDG TUNE button:** Thetis only sends RF for a tune it started itself (CTRL+TUN). This cannot be changed from the Pico firmware: the modified Thetis reads the IO Board input pins and starts the RF when the LDG pulls KEY low.
* **Reset / bypass:** Thetis by MI0BOT never sends the bypass command (value 2) to the firmware. The modified Thetis v2.10.3.15 sends it with SHIFT+TUN (requires firmware v1.6).
* The firmware has its own safety timeout of 30 s ([Error Codes](#error-codes), 0xFD): only the modified Thetis v2.10.3.15 waits long enough to let the firmware or the LDG stop a failed tune.

<details>
<summary><b>▶ Manual workaround for v2.10.3.14 and earlier (tuning longer than 7 s)</b></summary>

1. Manually bypass final amplifier connected on J6 Out5
2. Hit TUN on Thetis, this should provide 10-25W for unlimited time
3. Hold "TUNE" on LDG tuner between >500ms and <2.5s, tuner will start up to 15s
4. Once tune achieve, turn off TUN on Thetis software and reengage final amplifier on J6 Out5

</details>

#### Thetis Modifications

The modified Thetis is now based on **Thetis v2.10.3.15 by MI0BOT** and adds:

* **Hardware TUNE button:** the TUNE button on the LDG front panel works, without CTRL+TUN in Thetis
* **Longer tuning timeout:** about 35 s instead of about 20 s, longer than the firmware safety timeout (30 s)
* **Tuner reset / bypass with SHIFT+TUN** (requires firmware v1.6): sends the bypass command (value 2, 70 ms START pulse). An Icom AH-4 goes to pass-thru (reset), the LDG toggles between bypass and its last tune in memory
* **CAT commands:** `ZZTT` (auto tune, same as CTRL+TUN) and `ZZTY` (tuner reset / bypass, same as SHIFT+TUN)
* **MIDI commands:** "HL2 Auto Tune" and "HL2 Tuner Reset/Bypass"

Download the release [**v2.10.3.15_va2cst_1**](https://github.com/Aleziss/OpenHPSDR-Thetis-HL2-Mods/releases/tag/v2.10.3.15_va2cst_1)
(zip with `Thetis.exe`, `CATStructs.xml` and `Midi2Cat.dll`, to copy over an installed Thetis v2.10.3.15).
Installation, source code changes and recompilation instructions are in the
[**OpenHPSDR-Thetis-HL2-Mods**](https://github.com/Aleziss/OpenHPSDR-Thetis-HL2-Mods) repository.
The older modified versions based on v2.10.3.14 are still available in its releases.

### Error Codes

|Code|Description|
|-|-|
|0x00|Success|
|0xFA|KEY not high at start - check wiring and pull-up resistor, or a tune was started from the LDG front panel|
|0xFB|Timeout - KEY never went low after START released|
|0xFC|Tuning failed - error pulse received from the AH-4 (never sent by the LDG)|
|0xFD|Safety timeout - tuning exceeded 30 seconds|

* Thetis only accepts 0, 1, 0xEE and 0xF0 and higher in the tuner register. Any other value makes Thetis cancel the tune, so the firmware never writes progress values.
* Thetis shows error codes as "I/O Board: Auto Tune Fault Code 0x..".
* Thetis has its own tuning timeout, often shorter than the firmware 30 s timeout, and only the modified Thetis sends the bypass command (value 2): see [Which Thetis version to use](#which-thetis-version-to-use).
* The LDG does not report a failed tune on its radio port: for the firmware, a failed tune looks like a success (0x00). Only the LDG front panel LEDs show the failure.

### How It Works

<details>
<summary><b>▶ START / KEY sequence, LDG vs AH-4</b></summary>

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

The LDG AT-1000 Pro II does not send an error code on the KEY line when tuning fails.
The IO Board cannot distinguish between a successful tune and a failed tune - in both cases
KEY returns high and the IO Board stops RF transmission (returns 0x00).
If tuning fails (insufficient RF, antenna too far out of range, etc.), the LDG will simply
abort and return to its previous state without any error indication to the IO Board.
Only the LDG front panel LEDs show the failure. A failed tune was measured at about 21.5 s.

The Icom AH-4 sends an error pulse on KEY when tuning fails: the firmware reports it as 0xFC.

</details>

---

## Amplifiers

> [!IMPORTANT]
> **Do not rely on software latency to protect your amplifier relays.**
> Set Thetis **RF Delay** according to the relay switching time of **your** final amplifier, and verify it with an oscilloscope if possible.

The Pico reads the HL2 EXTTR signal and keys the amplifiers itself:

|Situation|J6 Out5 (final amplifier)|J6 Out7 (driver amplifier)|
|-|-|-|
|RX → TX (MOX, TUN)|keyed first|keyed 10 ms later (T1)|
|TX → RX|released 10 ms later (T2)|released first|
|Automatic tuning (CTRL+TUN, or TUNE button on the tuner)|**bypassed** until the HL2 returns to RX|keyed: it gives the tuning power (10-25 W for the LDG)|

> [!WARNING]
> **T1 (10 ms) must always be shorter than Thetis RF Delay.** RF Delay must also be longer than the relay time of your final amplifier. T1 = 10 ms with a RF Delay of 30 ms respects this rule.

* **Driver + final amplifier:** driver KEY on J6 Out7, final amplifier KEY on J6 Out5.
* **One amplifier only:** choose the output according to **who gives the tuning power** during CTRL+TUN:

  |Your tuner tunes with|Connect the amplifier KEY to|During CTRL+TUN|
  |-|-|-|
  |the HL2 power alone (about 5 W, e.g. Icom AH-4: 5-15 W)|J6 Out5|amplifier bypassed, the tuner receives only the HL2 power|
  |more than the HL2 gives (e.g. LDG AT-1000 Pro II: 10-25 W)|J6 Out7|amplifier keyed: "Use Fixed Drive" sets the power sent to the tuner|

  ⚠️ An amplifier on Out5 with a tuner that needs more than 5 W: the tuner only receives the HL2 power and the tune fails.
* ⚠️ **High-gain amplifier on Out7** (for example an LDMOS amplifier that needs only 1-3 W of drive for full power): during CTRL+TUN, the power sent to the tuner is limited **only** by "Use Fixed Drive", and even the lowest drive level may be far too strong for the tuner. Before the first CTRL+TUN, measure the power at the tuner input (dummy load and wattmeter). If it is too strong, lower the amplifier's own power setting or add an attenuator between the HL2 and the amplifier.
* ⚠️ **Amplifier connected directly to the HL2 EXTTR RCA jack:** it is **not** protected by the sequencer. Like Out7, it stays keyed during CTRL+TUN (same caution with a high-gain amplifier). Move its KEY line to J6 Out7 to use the sequencer.

Why it matters, scope measurements, the VA2CST station example and a note on high SWR and the amplifier output relay: [docs/AMPLIFIER_SAFETY.md](docs/AMPLIFIER_SAFETY.md)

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

> **Operation Logic:**
> * **Logic 1:** J4 outputs **+5V** / J6 switch is **Closed** (Path to GND).
> * **Logic 0:** J4 outputs **0V** / J6 switch is **Open**.

---

## 🔀 RF Input Mode Control (ALT RX)

A physical SPDT switch on J8 In5 selects the RF input:

||Mode 0|Mode 2|
|-|-|-|
|RX input|HL2 ANT connector|ALT RX J9 (IO Board)|
|Pure Signal (J10)|Mixed with RX|TX feedback only|
|K2 T/R relay|Normal RX/TX switching|Fixed in RX position|
|Dedicated RX antenna|No|Yes|

|Signal|IO Board Pin|Function|
|-|-|-|
|**RF Input**|J8 pin 5 (GPIO06_In5)|Dedicated ALT RX antenna|
|**GND**|G1, G2 or G3|Shared Ground|

* Switch common (pin 1) → J8 pin 5 (In5 / GPIO06)
* Switch position 1 (pin 3) → P4 (already has R31 4.7K pullup to +5V on the IO Board)
* Switch position 2 (pin 2) → GND

![](./assets/ALT_RX_mode_0-2.png)

<details>
<summary><b>▶ Modes explained and implementation notes</b></summary>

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

#### Implementation Notes

* Mode change is detected on every polling cycle (1ms)
* In mode 2, GPIO02_RF3 follows RX/TX state via GPIO13_EXTTR (is_rx) already available in the main loop:

  * RX : RF3 = HIGH → routes J9 ALT RX to HL2
  * TX : RF3 = LOW → routes J10 Pure Signal to HL2
* INTTR (GPIO03) is held HIGH permanently in mode 2 — K2 stays in RX position
* Only `main.c` has been modified for this feature

</details>

---

## Credits

* Original IO Board firmware by Jim Ahlstrom N2ADR - https://github.com/jimahlstrom/HL2IOBoard
* Thetis for Hermes Lite 2 by Reid Campbell MI0BOT - https://github.com/mi0bot/OpenHPSDR-Thetis
* LDG AT-1000 Pro II with amp control, amplifier sequencer, BCD band decoder and ALT RX code modifications by Claude Perreault VA2CST - 2026
* Icom AH-4 protocol details from "AH-4 Design and Operation" by Christopher M. "Chris" Petersen, K9EQ

## License

MIT License - see original project for details
