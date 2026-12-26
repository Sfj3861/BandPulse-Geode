# BandPulse Geode

Android Geode companion mod for BandPulse Android. The mod reads the latest BPM from the Android app through the abstract local socket `bandpulse` and displays it in the top-right corner while a level is running.

## Requirements

- Geometry Dash 2.2091 on Android (arm64 build target).
- Geode SDK v6.2.0 or a compatible SDK.
- BandPulse Android app running with its foreground monitor service active.
- A BLE device that exposes the standard Heart Rate Service (0x180D).

## Build

Install Geode CLI, Android NDK, and the Android64 Geode SDK binaries, then run:

```sh
geode sdk install-binaries -p android64
geode build -p android64
```

The packaged `.geode` file is produced in the Android build directory.

## Transport

The APK owns Bluetooth and listens on Android's abstract local socket named `bandpulse`. The mod connects to that socket and reads newline-delimited `BPM=<integer>` messages. The last received value remains visible if no newer message arrives. The mod does not access Bluetooth itself.

## Compatibility status

The project targets GD 2.2091. Xiaomi Smart Band 11 Share HR compatibility still needs a real-device test: this implementation currently expects standard BLE Heart Rate Service notifications from the band.
