# Memory

All calculations use floating point, so a processor with an FPU is recommended.

## Heap

Heap for the default Arduino configuration (`MAX_CHANNELS` 2) at 44100 Hz, measured on a 64 bit desktop. The input,
output and PCM buffers (up to 8 kByte each) are not included:

| Format | Encoder | Decoder |
|--------|---------|---------|
| AAC-LC mono | 51 kByte | 41 kByte |
| AAC-LC stereo | 92 kByte | 41 kByte |
| HE-AAC v1 mono | 128 kByte | 92 kByte |
| HE-AAC v1 stereo | 187 kByte | 92 kByte |
| HE-AAC v2 stereo | 187 kByte | 113 kByte |

Lookup tables come on top. On the ESP32 and RP2350 the big ones (13 kByte for the encoder and 37 kByte for the decoder) are
allocated on the heap when the codec is opened for the first time, so that they can be in PSRAM. They are shared by all
instances and never released. A simple ESP32 sketch then needs about 32 kByte of static RAM in total with the encoder and
42 kByte with the decoder (12 kByte more with `FAAD_ENABLE_DAB`). On other processors all tables use static RAM.

## Stack

**The codecs also need a big stack**: about 10 kByte for the encoder, 9 kByte to decode HE-AAC and 2.5 kByte to decode
AAC-LC. This is more than many boards provide by default and a stack overflow leads to a crash:

- ESP32: the default is 8 kByte. Add `SET_LOOP_TASK_STACK_SIZE(16 * 1024);` to your sketch, or use a task with a 16 kByte stack.
- RP2040 / RP2350: the default is 4 kByte, which is only sufficient to decode AAC-LC. Use a FreeRTOS task with a 16 kByte stack for the rest.

## PSRAM

The heap of encoder and decoder and the big lookup tables are allocated in PSRAM if it is available. Otherwise the normal
heap is used.

With PSRAM you can use the encoder and the decoder together with WiFi on a regular ESP32: about 130 kByte of internal RAM were
still free in a test with both codecs open at 44100 Hz stereo. Without PSRAM there is not enough memory for this.

- ESP32: activate PSRAM in the Arduino Tools menu (or in menuconfig for ESP-IDF).
- RP2350: use the [arduino-pico](https://github.com/earlephilhower/arduino-pico) core and select a board with PSRAM. The RP2040 does not support PSRAM.

PSRAM is slower than internal RAM. If the processing is too slow, increase `FAAC_PSRAM_MIN_SIZE` to keep more blocks in
internal RAM: with e.g. 1000000 PSRAM is only used when the internal RAM is full (ESP32) or not at all (RP2350).
`FAAC_USE_PSRAM=0` uses the standard `malloc()`, which on the ESP32 can still select PSRAM for bigger blocks.

You can also provide your own allocator by defining both `AllocMemory` and `FreeMemory`.

The stack, the small lookup tables and the buffers of your sketch are not affected by these settings.
