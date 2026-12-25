
#ifndef DSP_H
#define DSP_H

#include <stdint.h>
#include <stdbool.h>

typedef struct Dsp Dsp;

#include "apu.h"
#include "statehandler.h"

// libble: the chip works in 32 steps a sample (dsp.c says what was changed and why)

typedef struct DspChannel {
  // pitch
  uint16_t pitchCounter;
  // brr decoding
  int16_t decodeBuffer[12];
  uint8_t bufferOffset;
  uint16_t decodeOffset;
  uint8_t blockOffset; // offset within brr block
  uint8_t startDelay;
  // adsr, envelope, gain
  uint8_t adsrRates[4]; // attack, decay (both as latched in V2), sustain, gain
  uint8_t adsrState; // 0: attack, 1: decay, 2: sustain, 3: release
  uint8_t sustainLevel;
  uint8_t gainSustainLevel;
  bool useGain; // as latched in V2
  uint8_t gainMode;
  bool directGain;
  uint16_t gainValue; // for direct gain
  uint16_t preclampGain; // for bent increase
  uint16_t gain;
  uint8_t envxOut; // the envelope the sample was made with, on its way to ENVX
  // output
  int8_t volumeL;
  int8_t volumeR;
} DspChannel;

struct Dsp {
  Apu* apu;
  // mirror ram
  uint8_t ram[0x80];
  // 8 channels
  DspChannel channel[8];
  // overarching
  uint8_t step; // 0-31 within the sample
  uint16_t counter;
  uint8_t flg; // FLG as written; after a reset the chip is muted and may not write echo, the register reads 0
  bool everyOther; // KON and KOFF are looked at in every second sample
  int8_t masterVolumeL;
  int8_t masterVolumeR;
  // registers as latched once a sample
  uint8_t kon, newKon, koff, pmon, non, eon, dir, esa;
  // what a voice hands from one of its stages to the next (one set: the stages of the voices do not overlap)
  uint8_t srcn;
  uint16_t dirAdr;
  uint16_t nextAdr;
  uint16_t pitch;
  uint8_t brrHeader;
  uint8_t brrByte;
  int16_t output; // the voice's sample, to be multiplied by its volume
  uint8_t looped;
  uint8_t endxBuf, envxBuf, outxBuf;
  // accumulation
  int16_t sampleOutL;
  int16_t sampleOutR;
  int16_t echoOutL;
  int16_t echoOutR;
  int16_t mainL;
  // noise
  int16_t noiseSample;
  uint8_t noiseRate;
  // echo
  bool echoWrites; // as latched in steps 28 and 29
  int8_t echoVolumeL;
  int8_t echoVolumeR;
  int8_t feedbackVolume;
  uint16_t echoAdr; // where this sample's echo is read and written
  uint16_t echoDelay;
  uint16_t echoLength;
  uint16_t echoBufferIndex;
  uint8_t firBufferIndex;
  int8_t firValues[8];
  int16_t firBufferL[8];
  int16_t firBufferR[8];
  int firSumL, firSumR;
  int16_t echoInL, echoInR; // out of the filter
  int16_t echoWriteL, echoWriteR; // into the buffer
  // sample ring buffer (1024 samples, *2 for stereo)
  int16_t sampleBuffer[0x400 * 2];
  uint16_t sampleOffset; // current offset in samplebuffer
};

Dsp* dsp_init(Apu* apu);
void dsp_free(Dsp* dsp);
void dsp_reset(Dsp* dsp);
void dsp_handleState(Dsp* dsp, StateHandler* sh);
void dsp_cycle(Dsp* dsp);
uint8_t dsp_read(Dsp* dsp, uint8_t adr);
void dsp_write(Dsp* dsp, uint8_t adr, uint8_t val);
void dsp_getSamples(Dsp* dsp, int16_t* sampleData, int samplesPerFrame);

#endif
