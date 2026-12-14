// This is firmware for the Hermes Lite 2 IO board designed by Jim Ahlstrom, N2ADR. It is
//   Copyright (c) 2022-2023 James C. Ahlstrom <jahlstr@gmail.com>.
//   It is licensed under the MIT license. See MIT.txt.
//
// Modified by Claude Perreault, VA2CST - Copyright (c) 2026
//   Changes: Added LDG AT-1000 Pro II antenna tuner support (firmware v1.7) and amplifier control on J6 Out5
//	 Changes: Added Yaesu 4-bit binary-coded decimal signal (Data A, B, C, D) BCD band data on J4/6 Out1-4
//	 BCD band decoding logic inspired by Dalton Williams (W5EIM) is used with original N2ADR logic control.
//	 Changes: Added RF Input mode control via J8 In5 (GPIO06_In5) for ALT RX (J9) and Pure Signal (J10)
//	 Changes: Added amplifier T/R sequencer - final amplifier on J6 Out5, driver amplifier on J6 Out7
//	 Changes: Tuner control works with both the Icom AH-4 and the LDG AT-1000 Pro II (see icom_ah4.c)
//	 Changes: Final amplifier also bypassed when tuning is started from the tuner front panel (v1.6.1)
//	 Changes: Both amplifiers stay released until the HL2 is powered (USB firmware upload) (v1.6.1)
//
// This firmware outputs the FT817 band voltage on J4 out8, controls an Icom AH-4 compatible
// antenna tuner (Icom AH-4 or LDG AT-1000 Pro II) on J6 Out6 / J8 In2, sequences a final
// amplifier on J6 Out5 and a driver amplifier on J6 Out7, outputs BCD band data on J4/6 Out1-4
// and provides ALT RX/PURE SIGNAL control for 2nd receive antenna.

#include "../hl2ioboard.h"
#include "../i2c_registers.h"

// These are the major and minor version numbers for firmware. You must set these.
uint8_t firmware_version_major = 1;
uint8_t firmware_version_minor = 3;

// Amplifier T/R sequencer timing in milliseconds
// Key-down: final amplifier (Out5) is keyed first, driver amplifier (Out7) is keyed DRIVER_KEY_DELAY_MS later.
// Key-up: driver amplifier (Out7) is released first, final amplifier (Out5) is released FINAL_RELEASE_DELAY_MS later.
// WARNING: DRIVER_KEY_DELAY_MS must always be shorter than the Thetis "RF Delay" setting.
// Otherwise RF reaches the driver amplifier before it is keyed (hot switching, and low power to the tuner).
#define DRIVER_KEY_DELAY_MS 10
#define FINAL_RELEASE_DELAY_MS 10

int main()
{
	static uint8_t current_tx_fcode = 0;
	static bool current_is_rx = true;
	static uint8_t tx_band = 0;
	static uint8_t rx_band = 0;
	static bool tuning_done = false;
	uint8_t band, fcode;
	bool is_rx;
	bool change_band;
	uint8_t i;
	static absolute_time_t tr_change_time;  // Time of the last T/R change on EXTTR
	static bool final_amp_on = false;		// Current state of the final amplifier output (Out5)
	bool final_amp_request;					// Final amplifier state requested by the amplifier control logic
	int64_t ms_since_tr_change;				// Time elapsed since the last T/R change

	stdio_init_all();
	configure_pins(false, true);
	configure_led_flasher();
	tr_change_time = get_absolute_time();

	while (1)
	{				 // Wait for something to happen
		sleep_ms(1); // This sets the polling frequency.
		// Control the antenna tuner (Icom AH-4 or LDG AT-1000 Pro II) - see icom_ah4.c.
		// START line is on J6 pin 6 and the KEY line is on J8 pin 2 with 4.7K pull-up to 5V (P3)
		IcomAh4(GPIO22_Out6, GPIO18_In2);
		// Poll for a changed Tx band, Rx band and T/R change
		change_band = false;
		is_rx = gpio_get(GPIO13_EXTTR); // true for receive, false for transmit
		// No amplifier keying before the HL2 is confirmed powered:
		// with the HL2 off and the Pico powered by USB (firmware upload), EXTTR reads low,
		// which looks like TX and would key both amplifiers. Stay in RX until EXTTR is seen high once.
		static bool hl2_seen_rx = false;
		if (is_rx)
			hl2_seen_rx = true;
		if (!hl2_seen_rx)
			is_rx = true;
		if (current_is_rx != is_rx)
		{
			current_is_rx = is_rx;
			change_band = true;
			tr_change_time = get_absolute_time(); // Start the sequencer timer
		}
		// Amplifier control on J6 Out5 (GPIO10_Out5)
		// Out5 HIGH = amplifier active (TX only, not during tuning)
		// Out5 LOW  = amplifier bypassed (RX, during tuning, or until RX confirmed after tuning)
		// Tuning started from the tuner front panel (TUNE button):
		// the tuner pulls KEY (J8 In2) low for the whole tuning cycle, before Thetis keys TUN,
		// while REG_ANTENNA_TUNER stays 0. KEY low is only trusted after KEY was seen high once,
		// so a floating In2 (no tuner, no pull-up) can never block the final amplifier.
		static bool key_seen_high = false;
		bool key_low = (gpio_get(GPIO18_In2) == 0);
		if (!key_low)
			key_seen_high = true;
		bool tuner_key_active = key_seen_high && key_low;
		if (Registers[REG_ANTENNA_TUNER] != 0 || tuner_key_active)
		{
			tuning_done = true;		  // Mark tuning as active
			final_amp_request = 0; // Bypass amplifier during tuning
		}
		else if (tuning_done && is_rx)
		{
			tuning_done = false;	  // Reset only when RX confirmed after tuning
			final_amp_request = 0; // Keep bypassed until RX confirmed
		}
		else if (is_rx || tuning_done)
		{
			final_amp_request = 0; // Bypass on RX or post-tuning TX
		}
		else
		{
			final_amp_request = 1; // TX normal - activate amplifier
		}
		// Amplifier T/R sequencer - final amplifier on J6 Out5, driver amplifier on J6 Out7
		ms_since_tr_change = absolute_time_diff_us(tr_change_time, get_absolute_time()) / 1000;
		if (!is_rx)
		{
			final_amp_on = final_amp_request;								  // Key-down: final amplifier first, no delay
			gpio_put(GPIO09_Out7, ms_since_tr_change >= DRIVER_KEY_DELAY_MS); // Driver keyed after delay, also during tuning
		}
		else
		{
			gpio_put(GPIO09_Out7, 0); // Key-up: driver released first, no delay
			if (ms_since_tr_change >= FINAL_RELEASE_DELAY_MS)
				final_amp_on = false; // Final amplifier released after delay
		}
		gpio_put(GPIO10_Out5, final_amp_on);
		// RF Input mode control via J8 In5 (GPIO06_In5)
		// In5 LOW  = Mode 0 : Normal HL2 Rx input, Pure Signal at J10 mixed with Rx
		// In5 HIGH = Mode 2 : ALT RX on J9 for Rx, Pure Signal at J10 for Tx
		static bool current_rf_mode = false; // false = mode 0, true = mode 2
		static bool current_rf_is_rx = true;
		bool rf_mode = gpio_get(GPIO06_In5);
		if (rf_mode != current_rf_mode || (rf_mode && is_rx != current_rf_is_rx))
		{
			current_rf_mode = rf_mode;
			current_rf_is_rx = is_rx;
			if (!rf_mode)
			{ // Mode 0 - normal HL2 Rx input
				gpio_put(GPIO03_INTTR, 0);
				gpio_put(GPIO02_RF3, 0);
			}
			else if (is_rx)
			{ // Mode 2 - Rx : ALT RX on J9
				gpio_put(GPIO03_INTTR, 1);
				gpio_put(GPIO02_RF3, 1);
			}
			else
			{ // Mode 2 - Tx : Pure Signal at J10
				gpio_put(GPIO03_INTTR, 1);
				gpio_put(GPIO02_RF3, 0);
			}
		}
		// Poll for a changed Tx frequency. The new_tx_fcode is set in the I2C handler.
		if (current_tx_fcode != new_tx_fcode)
		{
			uint8_t new_band = fcode2band(new_tx_fcode); // Convert the frequency code to a band code.
			if (new_band != 0)
			{ // Ignore invalid fcode (e.g. reset from Thetis on restart)
				current_tx_fcode = new_tx_fcode;
				tx_band = new_band;
				change_band = true;
				ft817_band_volts(tx_band); // Put the band voltage on J4 pin 8.
			}
			else
			{
				current_tx_fcode = 0; // Reset current_tx_fcode to force resync on next valid fcode
									  // without clearing tx_band to keep BCD decoder active
									  // Note: if HL2 is power cycled while Thetis remains open,
									  // a VFO touch or band change is required to resync the BCD decoder
			}
		}
		// Poll for a change in one of the twelve Rx frequencies. The rx_freq_changed is set in the I2C handler.
		if (rx_freq_changed)
		{
			rx_freq_changed = false;
			change_band = true;
			if (rx_freq_high == 0)
				rx_band = tx_band;
			else
				rx_band = fcode2band(rx_freq_high); // Convert the frequency code to a band code.
		}
		// Band decoder output for optional external filters or amplifier band switching
		// Out1-4 on J4/J6 - follows Yaesu BCD band data 4-bit binary-coded decimal signal (Data A, B, C, D)
		if (change_band)
		{
			change_band = false;
			if (tx_band == 0) // Tx band zero is a reset
				band = 0;
			//	else if (is_rx)
			//		band = rx_band; // Uncomment to activate BCD band decoder on TX only
			else
				band = tx_band;
			switch (band)
			{ // Set GPIO pins according to the band
			case BAND_160:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 0); // BCD Band Code B  J4 Pin 3 Gnd
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_80:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 0); // BCD Band Code A  J4 Pin 4 Gnd
				break;
			case BAND_60:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_40:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_30:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 1); // BCD Band Code C  J4 Pin 2 +5v
				gpio_put(GPIO20_Out3, 0); // BCD Band Code B  J4 Pin 3 Gnd
				gpio_put(GPIO11_Out4, 0); // BCD Band Code A  J4 Pin 4 Gnd
				break;
			case BAND_20:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 1); // BCD Band Code C  J4 Pin 2 +5v
				gpio_put(GPIO20_Out3, 0); // BCD Band Code B  J4 Pin 3 Gnd
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_17:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 1); // BCD Band Code C  J4 Pin 2 +5v
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 0); // BCD Band Code A  J4 Pin 4 Gnd
				break;
			case BAND_15:
				gpio_put(GPIO16_Out1, 0); // BCD Band Code D  J4 Pin 1 Gnd
				gpio_put(GPIO19_Out2, 1); // BCD Band Code C  J4 Pin 2 +5v
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_12:
				gpio_put(GPIO16_Out1, 1); // BCD Band Code D  J4 Pin 1 +5v
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 0); // BCD Band Code B  J4 Pin 3 Gnd
				gpio_put(GPIO11_Out4, 0); // BCD Band Code A  J4 Pin 4 Gnd
				break;
			case BAND_10:
				gpio_put(GPIO16_Out1, 1); // BCD Band Code D  J4 Pin 1 +5v
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 0); // BCD Band Code B  J4 Pin 3 Gnd
				gpio_put(GPIO11_Out4, 1); // BCD Band Code A  J4 Pin 4 +5v
				break;
			case BAND_6:				  // Not available on HL2
				gpio_put(GPIO16_Out1, 1); // BCD Band Code D  J4 Pin 1 +5v
				gpio_put(GPIO19_Out2, 0); // BCD Band Code C  J4 Pin 2 Gnd
				gpio_put(GPIO20_Out3, 1); // BCD Band Code B  J4 Pin 3 +5v
				gpio_put(GPIO11_Out4, 0); // BCD Band Code A  J4 Pin 4 Gnd
				break;
			default: // This includes band zero (reset)
				gpio_put(GPIO16_Out1, 0);
				gpio_put(GPIO19_Out2, 0);
				gpio_put(GPIO20_Out3, 0);
				gpio_put(GPIO11_Out4, 0);
			}
		}
	}
}