# Configuration

Define these before compiling (e.g. via `build_opt.h` or `-D...`) to override the defaults:

| Define | Default | Description |
|--------|---------|-------------|
| `MAX_CHANNELS` | 2 on Arduino and ESP-IDF, otherwise 8 | Maximum number of channels (1-8) |
| `FAAC_ENCODER_SBR` | 1 | Encoder: HE-AAC v1 |
| `FAAC_ENCODER_PS` | 0 | Encoder: HE-AAC v2 (needs SBR) |
| `FAAC_ENCODER_DRC` | 1 | Encoder: dynamic range control |
| `FAAC_SBR_DECIMATION` | 1 | Encoder: SBR analysis density (1 = full quality, up to 8 = faster) |
| `FAAD_DISABLE_SBR` | undefined | Decoder: no HE-AAC v1 and v2 |
| `FAAD_DISABLE_PS` | undefined | Decoder: no HE-AAC v2 |
| `FAAD_DISABLE_DRC` | undefined | Decoder: no dynamic range control |
| `FAAD_DISABLE_DAB` | 1 on Arduino and ESP-IDF, otherwise undefined | Decoder: no DAB+ (960 sample frames), saves about 12 kByte of static RAM |
| `FAAD_ENABLE_DAB` | undefined | Decoder: define it to support DAB+ on Arduino and ESP-IDF |
| `FAAC_USE_PSRAM` | 1 | Allocate the codec state in PSRAM if available (ESP32, RP2350): see [PSRAM](memory.md#psram) |
| `FAAC_PSRAM_MIN_SIZE` | 4096 | Smaller blocks stay in internal RAM |
| `FAAC_DYNAMIC_TABLES` | 1 on ESP32 and RP2350, otherwise 0 | Allocate the big lookup tables on the heap (PSRAM) instead of using static RAM |
| `FAAC_NO_CONST_TABLES` | undefined | Calculate the lookup tables in RAM instead of storing them in flash. No effect with 3.1.2: see [Versions and Restrictions](versions.md) |

## CMake

In the desktop build use these CMake options instead (e.g. `cmake -DFAAC_ENCODER_PS=ON ..`):
`FAAC_MAX_CHANNELS`, `FAAC_ENCODER_SBR`, `FAAC_ENCODER_PS`, `FAAC_ENCODER_DRC`, `FAAD_DISABLE_SBR`,
`FAAD_DISABLE_PS`, `FAAD_DISABLE_DRC`, `FAAD_DISABLE_DAB`.
