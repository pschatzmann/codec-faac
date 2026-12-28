// Encodes a 440 Hz sine tone to AAC-LC (ADTS) and prints the size and the
// encoding time of each frame
//
// The encoder needs about 10 kByte of stack: this is more than the default on
// many boards (see docs/memory.md)
#include "faac.h"

#ifdef ESP32
SET_LOOP_TASK_STACK_SIZE(16 * 1024);
#endif

const uint32_t sample_rate = 44100;
const uint32_t channels = 1;

faac_encoder *encoder = nullptr;
faac_encoder_info info;
int16_t *pcm = nullptr;
uint8_t *aac = nullptr;
float phase = 0.0f;

void stop(const char *msg) {
  Serial.println(msg);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  faac_params params;
  faac_params_init(&params, sizeof(params));
  params.sample_rate = sample_rate;
  params.channels = channels;
  params.bit_rate = 64000;  // for all channels
  params.object_type = FAAC_OBJ_LC;
  params.stream_format = FAAC_STREAM_ADTS;
  params.input_format = FAAC_INPUT_16BIT;
  faac_status status = faac_encoder_open(&params, &encoder);
  if (status != FAAC_OK) stop(faac_strerror(status));

  // determine the buffer sizes
  info.struct_size = sizeof(info);
  status = faac_encoder_get_info(encoder, &info);
  if (status != FAAC_OK) stop(faac_strerror(status));
  pcm = (int16_t *)malloc(info.frame_samples * channels * sizeof(int16_t));
  aac = (uint8_t *)malloc(info.max_output_bytes);
  if (pcm == nullptr || aac == nullptr) stop("not enough memory");
}

void loop() {
  // provide the pcm data
  for (uint32_t i = 0; i < info.frame_samples; i++) {
    int16_t sample = 10000.0f * sinf(phase);
    phase += 2.0f * (float)PI * 440.0f / sample_rate;
    if (phase > 2.0f * (float)PI) phase -= 2.0f * (float)PI;
    for (uint32_t ch = 0; ch < channels; ch++) pcm[i * channels + ch] = sample;
  }

  // the first calls provide no output
  uint32_t written = 0;
  uint32_t start = micros();
  faac_status status =
      faac_encoder_encode(encoder, pcm, info.frame_samples * channels, aac,
                          info.max_output_bytes, &written);
  uint32_t duration = micros() - start;
  if (status != FAAC_OK) stop(faac_strerror(status));

  Serial.print("bytes: ");
  Serial.print(written);
  Serial.print(" / us: ");
  Serial.println(duration);
}
