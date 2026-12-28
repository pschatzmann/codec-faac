# Versions and Restrictions

This library is based on the upstream release **3.1.2**.

## Versions

- Only faac 3.1 or later is supported by the tools.
- The encoder API has changed compared to faac 2.x, e.g. `num_channels` is now `channels`, `output_format` is now
  `stream_format`, and `bit_rate` is for the whole stream and not per channel.
- The decoder API is different from [codec-faad2](https://github.com/pschatzmann/codec-faad2) (`NeAACDec...`).
- 3.1.2 always calculates the lookup tables in RAM. Later versions (currently only the upstream `master` branch) can store
  them in flash. This is then activated automatically on Arduino and ESP-IDF and saves about 20 to 60 kByte of RAM per codec.

## Restrictions of 3.1.2

- The decoder rejects streams with more than `MAX_CHANNELS` channels, even if you request a downmix: on Arduino and ESP-IDF this
  is anything above stereo, unless you increase `MAX_CHANNELS`.
- HE-AAC encoding needs a sample rate of at least 32000 Hz. HE-AAC v2 encoding also needs stereo input and `FAAC_ENCODER_PS=1`.
- The profiles MAIN, SSR, LTP, LD, ELD and USAC, and the formats ADIF and LATM are not supported.
- The upstream resampler (libfaar), the MP4 muxer (libfaam) and the command line tools are not included.

See also the [memory and stack requirements](memory.md).
