# codec-faac

[![Arduino Library](https://img.shields.io/badge/Arduino-Library-blue.svg)](https://www.arduino.cc/reference/en/libraries/)
[![IDF Component](https://img.shields.io/badge/IDF-Component-blue.svg)](https://github.com/pschatzmann/codec-faac)
[![CMake](https://img.shields.io/badge/CMake-Supported-blue.svg)](https://cmake.org/)
[![License: LGPL v2.1](https://img.shields.io/badge/License-LGPL_v2.1-green.svg)](COPYING)

Arduino (and CMake) packaging of [FAAC](https://github.com/FreewareAdvancedAudio/faac), the Freeware Advanced Audio Coder.
It provides both an AAC encoder and an AAC decoder:

| Library | Header | Functionality |
|---------|--------|---------------|
| libfaac | `faac.h` | Encoder: AAC-LC, HE-AAC v1 (SBR) and optionally HE-AAC v2 (PS) to ADTS or raw AAC |
| libfaad3 | `faad3.h` | Decoder: AAC-LC, HE-AAC v1 (SBR), HE-AAC v2 (PS) and optionally DAB+ from ADTS or raw AAC |

The license is LGPL 2.1 or later – see [COPYING](COPYING). The use of AAC may require patent royalties.

## Recommended Usage

I recommend to use this library together with the [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools), so that you can
easily combine the codec with different audio sources and sinks (e.g. I2S, files or URLs) instead of calling the C API directly.
Further information can be found in the [Wiki on Encoding and Decoding of Audio](https://github.com/pschatzmann/arduino-audio-tools/wiki/Encoding-and-Decoding-of-Audio).

## Documentation

| Document | Content |
|----------|---------|
| [Encoder API](docs/encoder.md) | How to encode PCM to AAC |
| [Decoder API](docs/decoder.md) | How to decode AAC to PCM |
| [Configuration](docs/configuration.md) | Defines and CMake options |
| [Memory](docs/memory.md) | Heap, **stack requirements** (more than the default on many boards) and PSRAM |
| [Versions and Restrictions](docs/versions.md) | Supported upstream versions, API changes and limitations |
| [Development](docs/development.md) | Project layout and how to update from upstream |

Examples: [encode-sine](examples/encode-sine/encode-sine.ino) and [decode-sine](examples/decode-sine/decode-sine.ino).

## Installation

For Arduino, you can download the library as zip and call include Library -> zip library. Or you can git clone this project into the Arduino libraries folder e.g. with

```
cd  ~/Documents/Arduino/libraries
git clone https://github.com/pschatzmann/codec-faac.git
```

This project can also be built and tested on your desktop with cmake:

```
cd codec-faac
mkdir build
cd build
cmake ..
make
ctest
```

Use it from another project with `add_subdirectory(codec-faac)` and link against `faac` (encoder) and/or `faad3` (decoder).
The directory can also be used as an ESP-IDF component.
