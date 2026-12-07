#include <libavcodec/avcodec.h>
#include <opus/opus.h>
#include <stdio.h>

#ifdef VERIFY_ENCODERS
  #include <libavcodec/cbs.h>
#endif

static int open_decoder(const AVCodec *codec, const char *label) {
  AVCodecContext *context = codec ? avcodec_alloc_context3(codec) : NULL;
  if (!context || avcodec_open2(context, codec, NULL) < 0) {
    fprintf(stderr, "Could not initialize %s decoder\n", label);
    avcodec_free_context(&context);
    return 1;
  }
  printf("Initialized %s decoder\n", codec->name);
  avcodec_free_context(&context);
  return 0;
}

int main(void) {
#ifdef VERIFY_ENCODERS
  CodedBitstreamContext *bitstream = NULL;
  if (ff_cbs_init(&bitstream, AV_CODEC_ID_H264, NULL) < 0) {
    fprintf(stderr, "Could not initialize Sunshine's CBS helper\n");
    return 1;
  }
  ff_cbs_close(&bitstream);

  const char *encoders[] = {"mpeg2video", "h263p"};
  for (unsigned int i = 0; i < sizeof(encoders) / sizeof(encoders[0]); ++i) {
    if (!avcodec_find_encoder_by_name(encoders[i])) {
      fprintf(stderr, "Missing %s encoder\n", encoders[i]);
      return 1;
    }
  }
  if (!avcodec_find_encoder(AV_CODEC_ID_H264)) {
    fprintf(stderr, "Missing H.264 encoder\n");
    return 1;
  }
#else
  if (avcodec_find_encoder(AV_CODEC_ID_H264)) {
    fprintf(stderr, "Decoder-only package contains an H.264 encoder\n");
    return 1;
  }
#endif

#ifdef VERIFY_DECODERS
  const enum AVCodecID decoders[] = {AV_CODEC_ID_H264, AV_CODEC_ID_HEVC, AV_CODEC_ID_AV1, AV_CODEC_ID_MPEG2VIDEO, AV_CODEC_ID_H263P};

  for (unsigned int i = 0; i < sizeof(decoders) / sizeof(decoders[0]); ++i) {
    if (open_decoder(avcodec_find_decoder(decoders[i]), avcodec_get_name(decoders[i]))) {
      return 1;
    }
  }
  if (open_decoder(avcodec_find_decoder_by_name("opus"), "native Opus")) {
    return 1;
  }
#else
  void *iterator = NULL;
  const AVCodec *codec;
  while ((codec = av_codec_iterate(&iterator))) {
    if (av_codec_is_decoder(codec)) {
      fprintf(stderr, "Encoder-only package contains the %s decoder\n", codec->name);
      return 1;
    }
  }
#endif

  int error;
  OpusDecoder *opus = opus_decoder_create(48000, 2, &error);
  if (!opus || error != OPUS_OK) {
    fprintf(stderr, "Could not initialize Opus decoder\n");
    return 1;
  }
  opus_decoder_destroy(opus);
  return 0;
}
