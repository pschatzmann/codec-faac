/*
 * Encodes a sine tone, decodes the result and checks format, level and frequency.
 * All object types which are supported by both libraries are tested.
 *
 * roundtrip            executes the tests
 * roundtrip file.aac   writes 0.5 seconds of a mono AAC-LC (ADTS) sine tone
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "faac.h"
#include "faad3.h"

#define FREQUENCY 440
#define AMPLITUDE 10000

typedef struct {
  uint8_t *data;
  size_t len;
  uint8_t asc[14];
  uint32_t asc_size;
} Stream;

/* Encodes the tone; each frame is stored with a 32 bit length if raw is requested */
static int encode(int object_type, int raw, uint32_t rate, uint32_t channels, uint32_t bit_rate,
                  uint32_t frames, Stream *stream) {
  faac_params params;
  faac_encoder *encoder = NULL;
  faac_encoder_info info = {.struct_size = sizeof(info)};
  faac_status status = faac_params_init(&params, sizeof(params));
  params.sample_rate = rate;
  params.channels = channels;
  params.bit_rate = bit_rate;
  params.object_type = object_type;
  params.stream_format = raw ? FAAC_STREAM_RAW : FAAC_STREAM_ADTS;
  if (status == FAAC_OK) status = faac_encoder_open(&params, &encoder);
  if (status == FAAC_OK) status = faac_encoder_get_info(encoder, &info);
  if (status != FAAC_OK) {
    printf("open encoder: %s\n", faac_strerror(status));
    return 0;
  }
  memcpy(stream->asc, info.asc, sizeof(stream->asc));
  stream->asc_size = info.asc_size;

  int16_t *pcm = malloc(info.frame_samples * channels * sizeof(int16_t));
  uint8_t *out = malloc(info.max_output_bytes);
  uint32_t written = 0, n = 0;
  stream->len = 0;
  stream->data = NULL;
  for (uint32_t frame = 0;; frame++) {
    uint32_t samples = 0; /* 0 = flush */
    if (n < frames) {
      uint32_t count = frames - n < info.frame_samples ? frames - n : info.frame_samples;
      for (uint32_t i = 0; i < count; i++, n++)
        for (uint32_t ch = 0; ch < channels; ch++)
          pcm[samples++] = (int16_t)(AMPLITUDE * sin(2.0 * 3.14159265358979 * FREQUENCY * n / rate));
    }
    status = faac_encoder_encode(encoder, pcm, samples, out, info.max_output_bytes, &written);
    if (status != FAAC_OK) {
      printf("encode: %s\n", faac_strerror(status));
      break;
    }
    if (samples == 0 && written == 0) break;
    if (written == 0) continue;
    stream->data = realloc(stream->data, stream->len + written + 4);
    if (raw) {
      memcpy(stream->data + stream->len, &written, 4);
      stream->len += 4;
    }
    memcpy(stream->data + stream->len, out, written);
    stream->len += written;
  }
  free(pcm);
  free(out);
  faac_encoder_close(&encoder);
  return status == FAAC_OK && stream->len > 0;
}

static int decode_and_check(const Stream *stream, int raw, uint32_t rate, uint32_t channels,
                            uint32_t frames) {
  faad_config config;
  faad_decoder *decoder = NULL;
  faad_stream_info info = {.struct_size = sizeof(info)};
  faad_config_init(&config, sizeof(config));
  config.stream_format = raw ? FAAD_STREAM_RAW : FAAD_STREAM_ADTS;
  faad_status status = faad_decoder_open(&config, raw ? stream->asc : NULL, raw ? stream->asc_size : 0, &decoder);
  if (status == FAAD_OK) status = faad_decoder_get_info(decoder, &info);
  if (status != FAAD_OK) {
    printf("open decoder: %s\n", faad_strerror(status));
    return 0;
  }
  uint32_t capacity = info.max_output_bytes;
  int16_t *pcm = malloc(capacity);
  uint32_t total = 0, crossings = 0, checked = 0;
  double energy = 0;
  int last = 0, ok = 1;
  for (size_t pos = 0; pos < stream->len && ok;) {
    uint32_t size = (uint32_t)(stream->len - pos), consumed, written, flags;
    if (raw) {
      memcpy(&size, stream->data + pos, 4);
      pos += 4;
    }
    status = faad_decode_frame(decoder, stream->data + pos, size, &consumed, pcm, capacity, &written, &flags);
    if (status != FAAD_OK || consumed == 0 || (flags & (FAAD_FRAME_CONCEALED | FAAD_FRAME_DEGRADED))) {
      printf("decode: %s, flags %u\n", faad_strerror(status), (unsigned)flags);
      ok = 0;
    }
    pos += raw ? size : consumed;
    info.struct_size = sizeof(info);
    faad_decoder_get_info(decoder, &info);
    if (written == 0) continue;
    uint32_t count = written / sizeof(int16_t) / info.channels;
    for (uint32_t i = 0; i < count; i++, total++) {
      /* ignore the start and the end of the tone */
      if (total < frames / 4 || total >= frames * 3 / 4) continue;
      int value = pcm[i * info.channels + info.channels - 1];
      if (channels > 2) value = pcm[i * info.channels]; /* the last one might be the LFE */
      if (checked++ > 0 && last < 0 && value >= 0) crossings++;
      last = value;
      energy += (double)value * value;
    }
  }
  free(pcm);
  faad_decoder_close(&decoder);

  double peak = checked ? sqrt(2.0 * energy / checked) : 0;
  double frequency = checked ? (double)crossings * rate / checked : 0;
  printf("  %u Hz, %u channels, object type %d, %u bytes: level %.0f, frequency %.1f\n",
         (unsigned)info.sample_rate, (unsigned)info.channels, (int)info.object_type,
         (unsigned)stream->len, peak, frequency);
  return ok && info.sample_rate == rate && info.channels == channels && total >= frames &&
         fabs(peak - AMPLITUDE) < AMPLITUDE * 0.1 && fabs(frequency - FREQUENCY) < 5;
}

static int test(const char *name, int object_type, int raw, uint32_t rate, uint32_t channels, uint32_t bit_rate) {
  Stream stream;
  printf("%s %s\n", name, raw ? "raw" : "adts");
  int ok = encode(object_type, raw, rate, channels, bit_rate, rate, &stream) &&
           decode_and_check(&stream, raw, rate, channels, rate);
  free(stream.data);
  printf("  %s\n", ok ? "ok" : "FAILED");
  return ok ? 0 : 1;
}

int main(int argc, char **argv) {
  if (argc == 2) {
    Stream stream;
    if (!encode(FAAC_OBJ_LC, 0, 44100, 1, 64000, 22050, &stream)) return 1;
    FILE *file = fopen(argv[1], "wb");
    if (file == NULL) return 1;
    fwrite(stream.data, 1, stream.len, file);
    free(stream.data);
    return fclose(file) == 0 ? 0 : 1;
  }

  faac_library_info encoder = {.struct_size = sizeof(encoder)};
  faad_library_info decoder = {.struct_size = sizeof(decoder)};
  if (faac_get_library_info(&encoder) != FAAC_OK || faad_get_library_info(&decoder) != FAAD_OK) return 1;
  printf("encoder %s: %u channels, flags %u\n", encoder.version, (unsigned)encoder.max_channels, (unsigned)encoder.flags);
  printf("decoder %s: %u channels, flags %u\n", decoder.version, (unsigned)decoder.max_channels, (unsigned)decoder.flags);

  int failed = 0;
  for (int raw = 0; raw < 2; raw++) {
    failed += test("LC mono", FAAC_OBJ_LC, raw, 44100, 1, 64000);
    if (MAX_CHANNELS >= 2) failed += test("LC stereo", FAAC_OBJ_LC, raw, 48000, 2, 128000);
    if (MAX_CHANNELS >= 6) failed += test("LC 5.1", FAAC_OBJ_LC, raw, 48000, 6, 384000);
    if ((encoder.flags & FAAC_LIB_SBR) && (decoder.flags & FAAD_LIB_SBR)) {
      failed += test("HE-AAC v1 mono", FAAC_OBJ_HE_AAC_V1, raw, 44100, 1, 32000);
      if (MAX_CHANNELS >= 2) failed += test("HE-AAC v1 stereo", FAAC_OBJ_HE_AAC_V1, raw, 44100, 2, 48000);
    }
    if ((encoder.flags & FAAC_LIB_PS) && (decoder.flags & FAAD_LIB_PS))
      failed += test("HE-AAC v2 stereo", FAAC_OBJ_HE_AAC_V2, raw, 44100, 2, 24000);
  }
  printf("%d failed\n", failed);
  return failed ? 1 : 0;
}
