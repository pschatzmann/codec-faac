// Decodes an AAC-LC (ADTS) sine tone from flash and prints the format, the number
// of samples, the peak level and the decoding time of each frame
#include "faad3.h"
#include "sine_aac.h"

#ifdef ESP32
// HE-AAC needs more than the default of 8 kByte
SET_LOOP_TASK_STACK_SIZE(16 * 1024);
#endif

faad_decoder *decoder = nullptr;
faad_stream_info info;
int16_t *pcm = nullptr;
uint32_t pcm_size = 0;
uint32_t pos = 0;

void stop(const char *msg) {
  Serial.println(msg);
  while (true) delay(1000);
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  faad_config config;
  faad_config_init(&config, sizeof(config));
  config.stream_format = FAAD_STREAM_ADTS;
  config.output_format = FAAD_OUTPUT_16BIT;
  faad_status status = faad_decoder_open(&config, nullptr, 0, &decoder);
  if (status != FAAD_OK) stop(faad_strerror(status));

  // determine the size of the pcm buffer
  info.struct_size = sizeof(info);
  status = faad_decoder_get_info(decoder, &info);
  if (status != FAAD_OK) stop(faad_strerror(status));
  pcm_size = info.max_output_bytes;
  pcm = (int16_t *)malloc(pcm_size);
  if (pcm == nullptr) stop("not enough memory");
}

void loop() {
  if (pos >= sine_aac_len) {
    faad_decoder_close(&decoder);
    free(pcm);
    stop("end");
  }

  // each call decodes one frame
  uint32_t consumed = 0, written = 0, flags = 0;
  uint32_t start = micros();
  faad_status status =
      faad_decode_frame(decoder, sine_aac + pos, sine_aac_len - pos, &consumed,
                        pcm, pcm_size, &written, &flags);
  uint32_t duration = micros() - start;
  if (status != FAAD_OK) Serial.println(faad_strerror(status));
  if (consumed == 0) stop("incomplete frame");
  pos += consumed;

  if (flags & FAAD_FRAME_FORMAT_CHANGED) {
    info.struct_size = sizeof(info);
    faad_decoder_get_info(decoder, &info);
    Serial.print("sample rate: ");
    Serial.print(info.sample_rate);
    Serial.print(" / channels: ");
    Serial.println(info.channels);
  }

  uint32_t samples = written / sizeof(int16_t);
  int peak = 0;
  for (uint32_t i = 0; i < samples; i++) {
    int value = pcm[i] < 0 ? -pcm[i] : pcm[i];
    if (value > peak) peak = value;
  }
  Serial.print("samples: ");
  Serial.print(samples);
  Serial.print(" / peak: ");
  Serial.print(peak);
  Serial.print(" / us: ");
  Serial.println(duration);
}
