// This is firmware for the Hermes Lite 2 IO board designed by Jim Ahlstrom, N2ADR. It is
//   Copyright (c) 2022-2025 James C. Ahlstrom <jahlstr@gmail.com>.
//   It is licensed under the MIT license. See MIT.txt.
//
// Modified by Claude Perreault, VA2CST - Copyright (c) 2026
//   Changes: Rewrote IcomAh4() to support LDG AT-1000 Pro II timing behavior
//            which differs from standard Icom AH-4 protocol
//   v1.6:    One "Icom mode" sequence for both the Icom AH-4 and the LDG AT-1000 Pro II.
//            Restored N2ADR's state numbers, bypass command and 0xFC error pulse detection.
//            Safety timeout raised to 30 seconds.
//            N2ADR's progress values (3, 4, 7) are NOT written to REG_ANTENNA_TUNER: Thetis
//            (MI0BOT, all versions checked up to 2026-06) cancels the tune on any value other
//            than 0, 1, 0xEE or 0xF0 and higher.
//
// This implements an Icom AH-4 compatible antenna tuner interface that works with both
// the Icom AH-4 and the LDG AT-1000 Pro II (firmware v1.7).
//
// Why one sequence works for both tuners (measured with an IC-7300 on 2026-12-01):
//   - A real Icom radio holds START for a FIXED time (~500 ms), releases it, then sends RF
//     if KEY is low. This matches figure 4 of the K9EQ document, not its text.
//   - The AH-4 pulls KEY low while START is still active, so KEY is already low when
//     START is released: RF is requested immediately.
//   - The LDG pulls KEY low ~10 ms AFTER START is released: RF is requested as soon as it does.
//   - The LDG needs START held >500ms and <2.5s. We use 560 ms, as in K9EQ figure 4
//     (the IC-7300 holds ~500 ms; 600 ms was also tested OK with the LDG).
//   - Not yet confirmed on a real AH-4: tolerance of a fixed 560 ms START, and RF sent
//     after START is released instead of while START is active (N2ADR original).
//
// Wiring - LDG AT-1000 Pro II (tested by VA2CST):
//   DO NOT POWER THE LDG TUNER WITH THE IO BOARD 12V SWITCHED LINE, USE EXTERNAL PSU
//   START line (ring) to J6 pin 6 (GPIO22_Out6 low-side switch)
//   KEY line (tip) to J8 pin 2 (GPIO18_In2) with 4.7Kohm 5V pull-up resistor (P3 on IO Board)
//   GND line (sleeve) to GND (G1 or G2 on IO Board)
//
// Wiring - Icom AH-4 (NOT tested by VA2CST):
//   N2ADR's original comment puts START on J4 pin 6 (same GPIO22 as J6 pin 6).
//   Do NOT use J4 for START: J4 is a 5V push-pull output (0V at rest, 5V when active), which is
//   the inverse of the Icom START logic. Tested with the LDG on J4: START is stuck active at rest
//   and the tuner behaves as if its TUNE button were held down.
//   Icom radios pull START to ground to assert it; the line is pulled up at rest (inside the
//   radio according to K9EQ, section 5). J6 pin 6 (low-side switch) matches this but has no
//   pull-up: an external pull-up may be needed for the AH-4. Verify the START line level
//   before connecting.
//
// Commands written by Thetis to REG_ANTENNA_TUNER:
//   1 - Tune request (CTRL+TUN)
//   2 - Bypass request (70 ms START pulse, tuner goes to bypass, KEY does not move)
//       Note: Thetis (MI0BOT) never writes 2 - there is no tuner bypass command in Thetis.
//
// Tuning sequence (state numbers as in N2ADR; REG_ANTENNA_TUNER stays at 1 until 0xEE):
//   1. Thetis writes 1 to REG_ANTENNA_TUNER
//   2. Pico verifies KEY is high before starting - returns 0xFA if not
//   3. State 4: Pico asserts START for 560ms then releases it
//   4. State 5: Pico waits up to 2 s for KEY low - returns 0xFB if it never comes
//   5. Pico sets REG_ANTENNA_TUNER to 0xEE to request RF from Thetis
//      (AH-4: 5-15 W, LDG: 10-25 W, common range: 10-15 W)
//   6. State 6: the tuner tunes and pulls KEY high when complete
//      Safety timeout of 30 seconds prevents indefinite transmission (0xFD)
//      (a failed LDG tune was measured at ~21.5 s)
//   7. State 7: Pico sets REG_ANTENNA_TUNER to 0 (no longer 0xEE: Thetis stops RF),
//      then waits 60 ms to check for the AH-4 error pulse
//   8. REG_ANTENNA_TUNER stays 0 (success) or becomes 0xFC (AH-4 error pulse)
//
// Bypass sequence:
//   1. Thetis writes 2 to REG_ANTENNA_TUNER
//   2. State 3: START pulse of 70 ms (register stays at 2), then REG_ANTENNA_TUNER = 0
//
// Error codes:
//   0x00 - Success
//   0xFA - KEY not high at start - check wiring and pull-up resistor
//          (also returned if a tune was started from the LDG front panel: KEY is low)
//   0xFB - Timeout - KEY never went low after START released
//   0xFC - Tuning failed - error pulse received from the AH-4
//          (the LDG does not report failures on the radio port: only its front panel LEDs show it)
//   0xFD - Safety timeout - tuning exceeded 30 seconds

#include "../hl2ioboard.h"
#include "../i2c_registers.h"

// Timing constants (milliseconds)
#define AH4_BYPASS_PULSE_MS     70      // START pulse for bypass (K9EQ fig. 6, measured on IC-7300)
#define AH4_START_HOLD_MS       560     // START hold time for a tune (K9EQ fig. 4 560 ms, IC-7300 ~500 ms, LDG >500 ms and <2.5 s)
#define AH4_KEY_WAIT_MS         2000    // Max wait for KEY low after START is released (0xFB)
#define AH4_TUNE_TIMEOUT_MS     30000   // Safety timeout while RF is active (0xFD)
#define AH4_ERROR_WINDOW_MS     60      // Wait after KEY high to detect the AH-4 error pulse (0xFC)

void IcomAh4(uint8_t AH4_START, uint8_t AH4_KEY)
{
    uint8_t reg;
    static uint8_t state_antenna_tuner = 0;  // Current state (not written to the register, see header)
    static absolute_time_t tuner_time0;      // Timer for state transitions

    // Elapsed time in the current timed step, in milliseconds
    int64_t elapsed_ms = absolute_time_diff_us(tuner_time0, get_absolute_time()) / 1000;

    switch (state_antenna_tuner)
    {
    case 0: // Idle - wait for a command from Thetis: 1 = tune, 2 = bypass
        reg = Registers[REG_ANTENNA_TUNER];
        if (reg == 1 || reg == 2)
        {
            state_antenna_tuner = reg;       // Go to state 1 (tune) or 2 (bypass)
            tuner_time0 = get_absolute_time();
        }
        break;

    // ---------------- Bypass ----------------
    case 2: // Bypass requested - begin the 70 ms START pulse
        gpio_put(AH4_START, 1);
        state_antenna_tuner = 3;              // Register stays at 2 during the pulse
        tuner_time0 = get_absolute_time();
        break;

    case 3: // Bypass - end the START pulse after 70 ms
        if (elapsed_ms >= AH4_BYPASS_PULSE_MS)
        {
            gpio_put(AH4_START, 0);
            state_antenna_tuner = 0;
            Registers[REG_ANTENNA_TUNER] = 0;  // Success
        }
        break;

    // ---------------- Tune ----------------
    case 1: // Tune requested - KEY must be high (pull-up present, tuner idle)
        if (gpio_get(AH4_KEY) == 0)
        {
            state_antenna_tuner = 0;
            Registers[REG_ANTENNA_TUNER] = 0xFA;  // KEY not high: wiring, or tune started from the LDG front panel
        }
        else
        {
            gpio_put(AH4_START, 1);               // Assert START to begin tuning
            state_antenna_tuner = 4;              // Register stays at 1 (Thetis waits for 0xEE)
            tuner_time0 = get_absolute_time();    // Start 560 ms START timer
        }
        break;

    case 4: // Hold START for a fixed 560 ms, then release it (Icom behavior)
        if (elapsed_ms >= AH4_START_HOLD_MS)
        {
            gpio_put(AH4_START, 0);               // Release START - LDG pulls KEY low ~10 ms later, AH-4 already did
            state_antenna_tuner = 5;              // Register stays at 1
            tuner_time0 = get_absolute_time();    // Start 2 s KEY timer
        }
        break;

    case 5: // Wait for KEY low - the tuner is ready for RF
        if (gpio_get(AH4_KEY) == 0)
        {
            state_antenna_tuner = 6;
            Registers[REG_ANTENNA_TUNER] = 0xEE;  // Instruct Thetis to begin CW Tx (10-15 W suits both tuners)
            tuner_time0 = get_absolute_time();    // Start 30 second safety timer
        }
        else if (elapsed_ms >= AH4_KEY_WAIT_MS)
        {
            state_antenna_tuner = 0;
            Registers[REG_ANTENNA_TUNER] = 0xFB;  // Timeout - KEY never went low
        }
        break;

    case 6: // RF active - wait for KEY high (tuning complete)
        if (gpio_get(AH4_KEY))
        {
            state_antenna_tuner = 7;
            Registers[REG_ANTENNA_TUNER] = 0;     // No longer 0xEE: Thetis stops RF (0xFC may follow)
            tuner_time0 = get_absolute_time();    // Start 60 ms error window
        }
        else if (elapsed_ms >= AH4_TUNE_TIMEOUT_MS)
        {
            state_antenna_tuner = 0;
            Registers[REG_ANTENNA_TUNER] = 0xFD;  // Safety timeout - force Thetis to stop RF
        }
        break;

    case 7: // After tuning, check for the AH-4 error pulse
            // A failing AH-4 raises KEY, waits 20 ms, pulls it low for 200 ms, then raises it again.
            // Reading KEY 60 ms after it went high falls inside that low pulse.
            // The LDG never sends this pulse: KEY stays high and the result is always 0.
        if (elapsed_ms >= AH4_ERROR_WINDOW_MS)
        {
            state_antenna_tuner = 0;
            if (gpio_get(AH4_KEY) == 0)
                Registers[REG_ANTENNA_TUNER] = 0xFC;  // Error pulse detected - tuning failed
            // else: register stays 0 - success
        }
        break;

    default: // Unknown state - release START and return to idle
        gpio_put(AH4_START, 0);
        state_antenna_tuner = 0;
        break;
    }
}
