# Encoder API

```cpp
#include "faac.h"

faac_params params;
faac_params_init(&params, sizeof(params));
params.sample_rate = 44100;
params.channels = 2;
params.bit_rate = 128000;  // for all channels
params.stream_format = FAAC_STREAM_ADTS;

faac_encoder *encoder = nullptr;
faac_status status = faac_encoder_open(&params, &encoder);
if (status != FAAC_OK) Serial.println(faac_strerror(status));

// info.frame_samples: samples per channel and frame; info.max_output_bytes: size of the output buffer
faac_encoder_info info;
info.struct_size = sizeof(info);
faac_encoder_get_info(encoder, &info);

// encode: the number of samples is for all channels, written can be 0
uint32_t written = 0;
faac_encoder_encode(encoder, pcm, info.frame_samples * 2, out, info.max_output_bytes, &written);

// at the end: call with 0 samples until written is 0
faac_encoder_encode(encoder, nullptr, 0, out, info.max_output_bytes, &written);
faac_encoder_close(&encoder);
```

See [src/faac.h](../src/faac.h), the example [encode-sine](../examples/encode-sine/encode-sine.ino) and the upstream
documentation of [libfaac](https://github.com/FreewareAdvancedAudio/faac/blob/master/docs/libfaac.md). The encoder needs a [big stack](memory.md#stack).
