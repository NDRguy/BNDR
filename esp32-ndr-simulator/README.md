# ESP32 bench NDR mapper simulator

This Arduino sketch implements the patent's core **measurement concept** as a
safe, non-clinical educational bench prototype:

- two virtual multipolar modes (unipolar and bipolar)
- virtual electrode selection
- virtual resistor setting from 0.1 ohm to 2 megaohm
- voltage and shunt-current ADC inputs
- instantaneous differential resistance: `dV/dI`
- negative differential-resistance (NDR) classification
- software-only hypothetical VI waveform demo
- serial status and configuration commands

It does **not**:
- deliver current or voltage to tissue
- control an implanted or external cardiac device
- switch real therapy electrodes
- implement diagnosis or automatic treatment

## Hardware

- ESP32 development board
- GPIO34: scaled voltage input
- GPIO35: shunt-voltage input
- 1 kOhm calibration shunt
- low-voltage isolated bench signal source

Never connect this circuit to a person. Never connect it to mains power.
Use the ESP32 as a passive input instrument and keep all test voltages within
the ADC range.

## Bench connection

The voltage input should use a divider so its output remains from 0 to 3.3 V.
Set `kVoltageDividerGain` to the inverse of the divider ratio.

The current input reads the voltage across `kShuntResistanceOhms`. For example,
a 1 kOhm shunt produces `1 mA/V`. Calibrate with a precision bench supply and
adjust `kShuntResistanceOhms` if needed.

The sketch does not output on DAC or PWM pins.

## Run the software-only demo

On an ESP32, enter `demo` in the Serial Monitor. It prints 16 hypothetical
voltage/current samples and their differential resistance. To choose another
sample count, enter `demo 32` (valid range: 4-100). The demo does not read ADC
pins, write to output pins, or deliver a signal.

Run the matching host-side demo without an ESP32:

```sh
python3 run_demo.py
```

An optional sample count can be supplied, for example `python3 run_demo.py 32`.

## Build

1. Open `esp32_ndr_simulator.ino` in Arduino IDE or PlatformIO.
2. Select an ESP32 board.
3. Upload at 115200 baud.
4. Use the Serial Monitor with "Newline" enabled.

Example:

```text
mode uni
resistor 1000
electrodes 1 1
interval 100
```

## Serial output

Each sample emits:

```text
STATE UNIPOLAR V=1.500000 I=0.001500 dR=1000.000000 OHM virtualR=1000.000 sensorE=1 returnE=1 NDR=NO
```

A negative `dR` indicates a negative differential resistance in the bench VI
trace. It is not an arrhythmia diagnosis.
