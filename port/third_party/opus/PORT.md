# Opus

[Opus](https://opus-codec.org) 1.5.2 (`opus-1.5.2.tar.gz`, SHA-256
`65c1d2f78b9f2fb20082c38cbe47c951ad5839345876e46941612ee87f9a7ce1`), the
codec of Halo 2 (MCC)'s sound effects (`port/linux/game/h2_sound_codec.c`,
`h2_sound.c`: made Xbox ADPCM for the sound cache, the way Custom Edition's
Ogg Vorbis sounds are). BSD 3-Clause licence: `COPYING`. The source is the
one OpenCE keeps for its voice chat (CC0-licensed project; Opus's own licence
stays BSD and is kept here with the files).

Only the decoder is kept: `include/` (without the multistream and projection
APIs), `src/` (`opus.c`, `opus_decoder.c`, `extensions.c`), `celt/` without
`celt_encoder.c`, and `silk/` without its encoder and the floating-point
encoder in `silk/float/`; no SIMD and no DNN code. `sources.txt` lists the
files the builds compile (`tools/linux_build.py`), as plain C with
`OPUS_BUILD`, `VAR_ARRAYS`, `HAVE_LRINTF` and `HAVE_LRINT` (the
floating-point decoder). Nothing in the files is changed.
