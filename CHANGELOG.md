# Deepena 2.0.0

Changes since [v1.0.0](https://github.com/bezowaczern/Deepena/releases/tag/v1.0.0).

## Reception and display

- Tap the area below the signal meter to show or hide a 47-row I/Q waterfall. Retuning keeps the previous rows when the mode and scale stay the same.
- On V102 receivers in SAM, USB and LSB on LW, MW and HF, AUTO requests a 17 kHz IF. The tuner captures 152 consecutive samples per row. A separate 36-tap FIR filters the demodulated audio when the IF is widened.
- The web panel shows the FIR cutoff, sample rate, frame rate and error counters under **FT → I/Q**. Export a block as CSV for offline analysis.
- The 151-point RF spectrum now supports panning, mode-specific spacing and peak selection. Hold **BW** in the spectrum to locate the strongest measured signal.

## Controls

- Hold **BW** on the home screen to select a tuning step. New mode-specific steps are also available in the browser.
- **Menu → Tuning → Freq. offset** adds separate corrections for LW/MW/HF and VHF, with confirmation before saving.
- **Help**, theme selection and waterfall controls are now on the main settings page. The I/Q statistics stay in the web panel.

## Compatibility and installation

Download **Deepena-2.0.0.zip** for the DP-666 with the PE5PVB 3.0.0 partition layout. Extract it and run the Windows, macOS or Linux launcher. Selecting a port immediately starts the application update at 921600 baud. The scripts do not repartition the device.

The 17 kHz DSP path is specific to V102 outside VHF. V205 and VHF retain the narrower acquisition path. A wider IF can affect AGC and opposite-sideband rejection. Turn off the waterfall for normal IF selectivity.

[Installation guide](https://github.com/bezowaczern/Deepena/blob/v2.0.0/README.md#flash-the-firmware) · [Instrukcja obsługi po polsku](https://github.com/bezowaczern/Deepena/blob/v2.0.0/docs/Deepena.md) · [Full comparison](https://github.com/bezowaczern/Deepena/compare/v1.0.0...v2.0.0)
