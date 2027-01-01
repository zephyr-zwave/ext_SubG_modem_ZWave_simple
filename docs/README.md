# ext_SubG_modem_ZWave_simple

A simple Z-Wave (ITU-T G.9959) modem performance model for
[ext_SubG_phy_v1](https://github.com/zephyr-zwave/ext_SubG_phy_v1). It receives the modulations of the
data rates R1 (9.6 kbit/s FSK, Manchester coded), R2 (40 kbit/s FSK) and R3 (100 kbit/s GFSK), and that of Z-Wave
Long Range (LR1, 100 kbit/s DSSS O-QPSK).

## The model

* The receive filter and the spectrum of a transmission are both flat, and as wide as the
  separation of the two frequencies plus the symbol rate: 59.2, 80 and 158 kHz for R1, R2 and R3
  (G.9959 Tables 7-2 and 7-4). For LR1 they are as wide as its chip rate, 800 kHz.
* Noise is the thermal noise in that bandwidth plus a noise figure.
* All other transmissions add their power, in the proportion in which they overlap with the
  filter, as if they were noise too. At least -55 dB of it gets in from anywhere in the band,
  which is about what the blocking requirement of G.9959 Table 7-9 at 1 MHz needs.
* The bit error rate is that of noncoherent FSK, 0.5·exp(-Eb/2N0), and for LR1 that of noncoherent
  detection of 16 orthogonal symbols.
* Detecting the preamble takes 4 right bits. Pure noise is never detected.
* RSSI measurements have a fixed error per device plus one per measurement.

With the default options frames of 10 to 20 bytes start to be lost at about -108 dBm (R3),
-111 dBm (R2) and -116 dBm (R1); G.9959 Table 7-8 requires -89, -92 and -95 dBm.

Limits: there is no difference between FSK and GFSK spectra, no capture effect other than that of
the signal to interference ratio, no phase noise or intermodulation, and no receiver saturation.

## Options

They go after `-argsdefmodem` (all devices) or `-argsmodem<nbr>` (one of them) in the command line
of the phy:

| Option | Default | |
|---|---|---|
| `-NFAna` | 8 dB | Noise figure of the analog part; it shows up in the RSSI |
| `-NFExtra` | 2 dB | Noise figure of the rest; it does not |
| `-NFloor` | -35 dB | Noise floor of the digital part: limits the SNR |
| `-PER` | 0 | Probability of missing a perfectly good packet |
| `-RSSI_offset_std` | 1 dB | Standard deviation of the fixed RSSI error of the device |
| `-RSSI_meas_noisedB_std` | 1.5 dB | Standard deviation of the error of each RSSI measurement |

## Building and testing

Place it in the `components` folder of a BabbleSim installation, next to ext_SubG_phy_v1, and run
`make everything` there. It is tested with the tests of ext_SubG_phy_v1.

## Attribution

Derived from BabbleSim's
[ext_2G4_modem_BLE_simple](https://github.com/BabbleSim/ext_2G4_modem_BLE_simple), Copyright Oticon
A/S and Nordic Semiconductor ASA, licensed under Apache-2.0, as this is: see [LICENSE](LICENSE).
