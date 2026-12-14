# Changelog

All versions of the HL2IOBoard-LDG-AT1000-ProII firmware, newest first. Back to the [README](README.md).

## (December 14th 2026): v1.6.1 Amplifier protection fixes

* **Final amplifier keyed during a tune started from the tuner front panel (fixed):** with the TUNE button on the LDG and the modified Thetis, the final amplifier (Out5) was keyed during tuning, because the tuner register stays 0 when the tune is not started by CTRL+TUN. The firmware now also bypasses the final amplifier while the tuner pulls KEY (J8 In2) low. The driver amplifier (Out7) is still keyed and gives the tuning power
* **Both amplifiers keyed during a firmware upload (fixed):** with the HL2 off and the Pico powered by USB, EXTTR reads low, which looked like TX and keyed both amplifiers. The firmware now stays in RX until the HL2 is powered (EXTTR seen high once)
* KEY low and EXTTR are only trusted after they were seen high once, so a floating input (no tuner, no pull-up) can never block the final amplifier
* only `main.c` was modified, `icom_ah4.c` is unchanged from v1.6
* tested with the LDG AT-1000 Pro II, the modified Thetis v2.10.3.15, the driver and the final amplifier: firmware upload, MOX, CTRL+TUN and the LDG TUNE button

## (December 4th 2026): documentation only

* [Thetis Power Settings](README.md#thetis-settings) updated: CTRL+TUN uses the "Use Fixed Drive" value in v2.10.3.15 too, even with "Use Tune Slider" selected
* [Known Limitations](README.md#which-thetis-version-to-use) rewritten as one table, newest to oldest Thetis version, updated for Thetis v2.10.3.15 by MI0BOT and the [modified Thetis v2.10.3.15](README.md#thetis-modifications) (hardware TUNE button, about 35 s tuning timeout, tuner reset / bypass with SHIFT+TUN, CAT and MIDI commands)
* README reorganized: duplicates removed, details in collapsible sections, version history moved to this file, amplifier background and measurements moved to [docs/AMPLIFIER_SAFETY.md](docs/AMPLIFIER_SAFETY.md)
* no firmware change: v1.6 is still the current firmware

## (December 3rd 2026): v1.6 One tuner sequence for the LDG and the Icom AH-4

* `icom_ah4.c` rewritten with the timing measured on an Icom IC-7300 driving the LDG AT-1000 Pro II

  * START is held for a fixed **560 ms** (was 600 ms), then released; RF is requested as soon as the tuner pulls KEY low
  * the LDG pulls KEY low just after START is released, an AH-4 already pulled it low during START: both are handled by the same code, without detection
* safety timeout raised from 20 s to **30 s** (a failed LDG tune was measured at about 21.5 s)
* new error code **0xFC**: tuning failed, error pulse received from an AH-4 (the LDG never sends it)
* bypass command (value 2, 70 ms START pulse) restored from the N2ADR code (Thetis does not send it today)
* only the values Thetis accepts are written to the tuner register (0, 1, 0xEE, 0xF0 and higher), see [Error Codes](README.md#error-codes)
* wiring table: corrected GPIO names for Out7 (`GPIO09_Out7`) and Out8 (`GPIO08_Out8`)
* tested with the LDG AT-1000 Pro II, Thetis v2.10.3.14 by MI0BOT and the [modified Thetis](README.md#thetis-modifications), amplifier sequencer included
* `main.c`: comments only, no code change
* documentation: new step-by-step [wiring example with Dupont jumpers](README.md#method-a---dupont-jumpers-no-soldered-wire) (no wire soldered under the PCB). Same pins and same signals as v1.5, the soldered method is still documented

## (November 30th 2026): v1.5 Amplifier Sequencer

> ⚠️ **Breaking change:** Out7 is no longer available for ALT RX control from Thetis. See the warning at the top of this page.

* added an amplifier sequencer: final amplifier on J6 Out5, driver amplifier on J6 Out7

  * on TX, the final amplifier is keyed first and the driver 10 ms later
  * on RX, the driver is released first and the final amplifier 10 ms later
* added [Amplifier Safety - TX Timing](docs/AMPLIFIER_SAFETY.md) section with scope measurements
* removed the optional ALT RX control from Thetis via Out7 (the physical switch on J8 In5 is still available)
* DB9 wiring example: driver amplifier KEY added on pin 4, existing pins unchanged
* Thetis RF timeout during CTRL+TUN (Issue #127) is fixed in Thetis v2.10.3.15 by MI0BOT
* only `main.c` was modified, `icom_ah4.c` is unchanged from v1.4

## (May 28th 2026): Timeout and Thetis mods

* modification to timeout from 15s to 20s on icom_ah4.c

  * publish new updated files to repo
* added [Thetis fix and mods](README.md#thetis-modifications)
* updated picture for wiring example
* modified some paraghaphs in this documentation

## (April 26th 2026): RF Input Mode Control

This new feature allows you to install a SPDT switch on J8 In5 to select between

* normal HL2 RX on ANT input with Pure Signal feedback on J10 (Mode 0) or
* dedicated receive antenna on ALT RX J9 with Pure Signal feedback on J10 (Mode 2).

You can [view information here](README.md#-rf-input-mode-control-alt-rx).

## Update (April 22nd 2026): BCD Band Decoder

This feature allows the IO Board to drive

* external Low Pass Filters (LPF) for Solid State Power Amplifiers (SSPA)
* band change control on amplifiers
* automatic antenna switches based on band changes.
* **Standard Yaesu BCD Output:** Outputs 4-bit band data on **J6/J4 Out1-4**.

You can [view table information](README.md#bcd-output-logic-table).
