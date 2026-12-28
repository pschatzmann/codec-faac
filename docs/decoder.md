# Decoder API

```cpp
#include "faad3.h"

faad_config config;
faad_config_init(&config, sizeof(config));
config.stream_format = FAAD_STREAM_ADTS;
config.output_format = FAAD_OUTPUT_16BIT;

// raw AAC needs the AudioSpecificConfig instead of nullptr, 0
faad_decoder *decoder = nullptr;
faad_status status = faad_decoder_open(&config, nullptr, 0, &decoder);
if (status != FAAD_OK) Serial.println(faad_strerror(status));

// info.max_output_bytes: size of the pcm buffer
faad_stream_info info;
info.struct_size = sizeof(info);
faad_decoder_get_info(decoder, &info);
uint32_t pcm_size = info.max_output_bytes;

// decode one frame
uint32_t consumed, written, flags;
status = faad_decode_frame(decoder, data, data_size, &consumed, pcm, pcm_size, &written, &flags);
if (flags & FAAD_FRAME_FORMAT_CHANGED) {
  info.struct_size = sizeof(info);
  faad_decoder_get_info(decoder, &info);  // info.sample_rate, info.channels
}

faad_decoder_close(&decoder);
```

See [src/faad3.h](../src/faad3.h), the example [decode-sine](../examples/decode-sine/decode-sine.ino) and the upstream
documentation of [libfaad](https://github.com/FreewareAdvancedAudio/faac/blob/master/docs/libfaad.md). HE-AAC needs a [big stack](memory.md#stack).
