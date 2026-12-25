
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "dsp.h"
#include "apu.h"
#include "statehandler.h"

static const int rateValues[32] = {
  0, 2048, 1536, 1280, 1024, 768, 640, 512,
  384, 320, 256, 192, 160, 128, 96, 80,
  64, 48, 40, 32, 24, 20, 16, 12,
  10, 8, 6, 5, 4, 3, 2, 1
};

static const int rateOffsets[32] = {
  0, 0, 1040, 536, 0, 1040, 536, 0, 1040, 536, 0, 1040, 536, 0, 1040, 536,
  0, 1040, 536, 0, 1040, 536, 0, 1040, 536, 0, 1040, 536, 0, 1040, 536, 0
};

static const int gaussValues[512] = {
  0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
  0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x002, 0x002, 0x002, 0x002, 0x002,
  0x002, 0x002, 0x003, 0x003, 0x003, 0x003, 0x003, 0x004, 0x004, 0x004, 0x004, 0x004, 0x005, 0x005, 0x005, 0x005,
  0x006, 0x006, 0x006, 0x006, 0x007, 0x007, 0x007, 0x008, 0x008, 0x008, 0x009, 0x009, 0x009, 0x00a, 0x00a, 0x00a,
  0x00b, 0x00b, 0x00b, 0x00c, 0x00c, 0x00d, 0x00d, 0x00e, 0x00e, 0x00f, 0x00f, 0x00f, 0x010, 0x010, 0x011, 0x011,
  0x012, 0x013, 0x013, 0x014, 0x014, 0x015, 0x015, 0x016, 0x017, 0x017, 0x018, 0x018, 0x019, 0x01a, 0x01b, 0x01b,
  0x01c, 0x01d, 0x01d, 0x01e, 0x01f, 0x020, 0x020, 0x021, 0x022, 0x023, 0x024, 0x024, 0x025, 0x026, 0x027, 0x028,
  0x029, 0x02a, 0x02b, 0x02c, 0x02d, 0x02e, 0x02f, 0x030, 0x031, 0x032, 0x033, 0x034, 0x035, 0x036, 0x037, 0x038,
  0x03a, 0x03b, 0x03c, 0x03d, 0x03e, 0x040, 0x041, 0x042, 0x043, 0x045, 0x046, 0x047, 0x049, 0x04a, 0x04c, 0x04d,
  0x04e, 0x050, 0x051, 0x053, 0x054, 0x056, 0x057, 0x059, 0x05a, 0x05c, 0x05e, 0x05f, 0x061, 0x063, 0x064, 0x066,
  0x068, 0x06a, 0x06b, 0x06d, 0x06f, 0x071, 0x073, 0x075, 0x076, 0x078, 0x07a, 0x07c, 0x07e, 0x080, 0x082, 0x084,
  0x086, 0x089, 0x08b, 0x08d, 0x08f, 0x091, 0x093, 0x096, 0x098, 0x09a, 0x09c, 0x09f, 0x0a1, 0x0a3, 0x0a6, 0x0a8,
  0x0ab, 0x0ad, 0x0af, 0x0b2, 0x0b4, 0x0b7, 0x0ba, 0x0bc, 0x0bf, 0x0c1, 0x0c4, 0x0c7, 0x0c9, 0x0cc, 0x0cf, 0x0d2,
  0x0d4, 0x0d7, 0x0da, 0x0dd, 0x0e0, 0x0e3, 0x0e6, 0x0e9, 0x0ec, 0x0ef, 0x0f2, 0x0f5, 0x0f8, 0x0fb, 0x0fe, 0x101,
  0x104, 0x107, 0x10b, 0x10e, 0x111, 0x114, 0x118, 0x11b, 0x11e, 0x122, 0x125, 0x129, 0x12c, 0x130, 0x133, 0x137,
  0x13a, 0x13e, 0x141, 0x145, 0x148, 0x14c, 0x150, 0x153, 0x157, 0x15b, 0x15f, 0x162, 0x166, 0x16a, 0x16e, 0x172,
  0x176, 0x17a, 0x17d, 0x181, 0x185, 0x189, 0x18d, 0x191, 0x195, 0x19a, 0x19e, 0x1a2, 0x1a6, 0x1aa, 0x1ae, 0x1b2,
  0x1b7, 0x1bb, 0x1bf, 0x1c3, 0x1c8, 0x1cc, 0x1d0, 0x1d5, 0x1d9, 0x1dd, 0x1e2, 0x1e6, 0x1eb, 0x1ef, 0x1f3, 0x1f8,
  0x1fc, 0x201, 0x205, 0x20a, 0x20f, 0x213, 0x218, 0x21c, 0x221, 0x226, 0x22a, 0x22f, 0x233, 0x238, 0x23d, 0x241,
  0x246, 0x24b, 0x250, 0x254, 0x259, 0x25e, 0x263, 0x267, 0x26c, 0x271, 0x276, 0x27b, 0x280, 0x284, 0x289, 0x28e,
  0x293, 0x298, 0x29d, 0x2a2, 0x2a6, 0x2ab, 0x2b0, 0x2b5, 0x2ba, 0x2bf, 0x2c4, 0x2c9, 0x2ce, 0x2d3, 0x2d8, 0x2dc,
  0x2e1, 0x2e6, 0x2eb, 0x2f0, 0x2f5, 0x2fa, 0x2ff, 0x304, 0x309, 0x30e, 0x313, 0x318, 0x31d, 0x322, 0x326, 0x32b,
  0x330, 0x335, 0x33a, 0x33f, 0x344, 0x349, 0x34e, 0x353, 0x357, 0x35c, 0x361, 0x366, 0x36b, 0x370, 0x374, 0x379,
  0x37e, 0x383, 0x388, 0x38c, 0x391, 0x396, 0x39b, 0x39f, 0x3a4, 0x3a9, 0x3ad, 0x3b2, 0x3b7, 0x3bb, 0x3c0, 0x3c5,
  0x3c9, 0x3ce, 0x3d2, 0x3d7, 0x3dc, 0x3e0, 0x3e5, 0x3e9, 0x3ed, 0x3f2, 0x3f6, 0x3fb, 0x3ff, 0x403, 0x408, 0x40c,
  0x410, 0x415, 0x419, 0x41d, 0x421, 0x425, 0x42a, 0x42e, 0x432, 0x436, 0x43a, 0x43e, 0x442, 0x446, 0x44a, 0x44e,
  0x452, 0x455, 0x459, 0x45d, 0x461, 0x465, 0x468, 0x46c, 0x470, 0x473, 0x477, 0x47a, 0x47e, 0x481, 0x485, 0x488,
  0x48c, 0x48f, 0x492, 0x496, 0x499, 0x49c, 0x49f, 0x4a2, 0x4a6, 0x4a9, 0x4ac, 0x4af, 0x4b2, 0x4b5, 0x4b7, 0x4ba,
  0x4bd, 0x4c0, 0x4c3, 0x4c5, 0x4c8, 0x4cb, 0x4cd, 0x4d0, 0x4d2, 0x4d5, 0x4d7, 0x4d9, 0x4dc, 0x4de, 0x4e0, 0x4e3,
  0x4e5, 0x4e7, 0x4e9, 0x4eb, 0x4ed, 0x4ef, 0x4f1, 0x4f3, 0x4f5, 0x4f6, 0x4f8, 0x4fa, 0x4fb, 0x4fd, 0x4ff, 0x500,
  0x502, 0x503, 0x504, 0x506, 0x507, 0x508, 0x50a, 0x50b, 0x50c, 0x50d, 0x50e, 0x50f, 0x510, 0x511, 0x511, 0x512,
  0x513, 0x514, 0x514, 0x515, 0x516, 0x516, 0x517, 0x517, 0x517, 0x518, 0x518, 0x518, 0x518, 0x518, 0x519, 0x519
};


/* libble: the chip in 32 steps a sample, one step each cycle of the sound CPU, as the hardware works
   (the description of the S-DSP's timing in the SNES hardware documentation: what is read, latched and
   written in which of the 32 steps). LakeSnes computed a whole sample at once at the first of the 32 cycles;
   then the echo buffer, the start of a voice after KON and what the sound CPU reads back (ENVX, OUTX, ENDX)
   can be a sample off. The arithmetic of a voice, the envelope, the BRR decoder and the echo filter is LakeSnes's.

   A sample: a voice passes nine stages, three voices are under way at a time:
     V1 address in the directory (with the sample number read one V1 earlier), read the sample number
     V2 read the directory (start or loop), latch the first ADSR register, pitch low
     V3 a: pitch high   b: BRR header and first byte   c: the sample: interpolate, envelope; KON, KOFF
     V4 decode BRR when four samples are used up, advance the pitch counter, output left
     V5 output right, ENDX     V6 OUTX     V7 ENDX written     V8 OUTX written     V9 ENVX written
   and the echo: 22 read left, 23 read right, 22-25 filter, 26 and 27 mix, 28 latch "may write", 29 write left
   and step the pointer, 30 write right. 27-30 latch the registers for all voices and run the rate counter.
   So KON is taken in step 30 of every second sample and seen by a voice in its next V3 (LakeSnes: the register itself,
   in the same sample: a voice began a sample early), the echo is written near the end of the sample,
   and ENVX, OUTX and ENDX change voice by voice in the course of a sample.
   Also changed: the rate counter has 30720 states (LakeSnes: 30721, one sample late every second).
   Not changed and not compared with anything: BRR blocks with a shift of 13-15 (no sample of this game has one). */
static int clamp16(int val);
static int clip16(int val);
static bool dsp_checkCounter(Dsp* dsp, int rate);
static void dsp_handleGain(Dsp* dsp, int ch);
static void dsp_decodeBrr(Dsp* dsp, int ch);
static int16_t dsp_getSample(Dsp* dsp, int ch);
static void dsp_handleNoise(Dsp* dsp);

Dsp* dsp_init(Apu* apu) {
  Dsp* dsp = malloc(sizeof(Dsp));
  dsp->apu = apu;
  return dsp;
}

void dsp_free(Dsp* dsp) {
  free(dsp);
}

void dsp_reset(Dsp* dsp) {
  Apu* apu = dsp->apu;
  memset(dsp, 0, sizeof(*dsp));
  dsp->apu = apu;
  dsp->ram[0x7c] = 0xff; // set ENDx
  dsp->everyOther = true;
  dsp->noiseSample = 0x4000;
  dsp->step = 0; // with this first step and everyOther set, every byte of the echo buffer is Mesen2's (tools/pclockstep.py --apu)
  dsp->flg = 0xe0; // reset, mute, no echo writes, though the register reads 0
}

void dsp_handleState(Dsp* dsp, StateHandler* sh) {
  sh_handleBools(sh, &dsp->everyOther, &dsp->echoWrites, NULL);
  sh_handleBytes(sh,
    &dsp->step, &dsp->flg, &dsp->noiseRate, &dsp->firBufferIndex, &dsp->kon, &dsp->newKon, &dsp->koff, &dsp->pmon, &dsp->non,
    &dsp->eon, &dsp->dir, &dsp->esa, &dsp->srcn, &dsp->brrHeader, &dsp->brrByte, &dsp->looped, &dsp->endxBuf,
    &dsp->envxBuf, &dsp->outxBuf, NULL
  );
  sh_handleBytesS(sh, &dsp->masterVolumeL, &dsp->masterVolumeR, &dsp->echoVolumeL, &dsp->echoVolumeR, &dsp->feedbackVolume,
    &dsp->firValues[0], &dsp->firValues[1], &dsp->firValues[2], &dsp->firValues[3], &dsp->firValues[4],
    &dsp->firValues[5], &dsp->firValues[6], &dsp->firValues[7], NULL
  );
  sh_handleWords(sh,
    &dsp->counter, &dsp->echoDelay, &dsp->echoLength, &dsp->echoBufferIndex, &dsp->echoAdr, &dsp->dirAdr,
    &dsp->nextAdr, &dsp->pitch, &dsp->sampleOffset, NULL
  );
  sh_handleWordsS(sh,
    &dsp->sampleOutL, &dsp->sampleOutR, &dsp->echoOutL, &dsp->echoOutR, &dsp->noiseSample, &dsp->output,
    &dsp->echoInL, &dsp->echoInR, &dsp->echoWriteL, &dsp->echoWriteR, &dsp->mainL,
    &dsp->firBufferL[0], &dsp->firBufferL[1], &dsp->firBufferL[2], &dsp->firBufferL[3], &dsp->firBufferL[4],
    &dsp->firBufferL[5], &dsp->firBufferL[6], &dsp->firBufferL[7], &dsp->firBufferR[0], &dsp->firBufferR[1],
    &dsp->firBufferR[2], &dsp->firBufferR[3], &dsp->firBufferR[4], &dsp->firBufferR[5], &dsp->firBufferR[6],
    &dsp->firBufferR[7], NULL
  );
  sh_handleIntsS(sh, &dsp->firSumL, &dsp->firSumR, NULL);
  for(int i = 0; i < 8; i++) {
    sh_handleBools(sh, &dsp->channel[i].useGain, &dsp->channel[i].directGain, NULL);
    sh_handleBytes(sh,
      &dsp->channel[i].bufferOffset, &dsp->channel[i].blockOffset,
      &dsp->channel[i].startDelay, &dsp->channel[i].adsrRates[0], &dsp->channel[i].adsrRates[1],
      &dsp->channel[i].adsrRates[2], &dsp->channel[i].adsrRates[3], &dsp->channel[i].adsrState,
      &dsp->channel[i].sustainLevel, &dsp->channel[i].gainSustainLevel, &dsp->channel[i].gainMode,
      &dsp->channel[i].envxOut, NULL
    );
    sh_handleBytesS(sh, &dsp->channel[i].volumeL, &dsp->channel[i].volumeR, NULL);
    sh_handleWords(sh,
      &dsp->channel[i].pitchCounter, &dsp->channel[i].decodeOffset, &dsp->channel[i].gainValue,
      &dsp->channel[i].preclampGain, &dsp->channel[i].gain, NULL
    );
    sh_handleWordsS(sh,
      &dsp->channel[i].decodeBuffer[0], &dsp->channel[i].decodeBuffer[1], &dsp->channel[i].decodeBuffer[2],
      &dsp->channel[i].decodeBuffer[3], &dsp->channel[i].decodeBuffer[4], &dsp->channel[i].decodeBuffer[5],
      &dsp->channel[i].decodeBuffer[6], &dsp->channel[i].decodeBuffer[7], &dsp->channel[i].decodeBuffer[8],
      &dsp->channel[i].decodeBuffer[9], &dsp->channel[i].decodeBuffer[10], &dsp->channel[i].decodeBuffer[11],
      NULL
    );
  }
  sh_handleByteArray(sh, dsp->ram, 0x80);
  if(!sh->saving) {
    // a state from outside: numbers that are used as an index stay in range
    dsp->step &= 31;
    dsp->firBufferIndex &= 7;
    dsp->noiseRate &= 31;
    memset(dsp->sampleBuffer, 0, sizeof(dsp->sampleBuffer));
    for(int i = 0; i < 8; i++) {
      dsp->channel[i].bufferOffset = (dsp->channel[i].bufferOffset & 12) % 12;
      dsp->channel[i].adsrState &= 3;
      for(int k = 0; k < 4; k++) dsp->channel[i].adsrRates[k] &= 31;
    }
  }
}

static int clamp16(int val) {
  return val < -0x8000 ? -0x8000 : (val > 0x7fff ? 0x7fff : val);
}

static int clip16(int val) {
  return (int16_t) (val & 0xffff);
}

static bool dsp_checkCounter(Dsp* dsp, int rate) {
  if(rate == 0) return false;
  return ((dsp->counter + rateOffsets[rate]) % rateValues[rate]) == 0;
}

// ---- the stages of a voice

static void dsp_v1(Dsp* dsp, int ch) {
  // the address belongs to the voice before this one: its sample number was read one V1 ago
  dsp->dirAdr = (dsp->dir << 8) + dsp->srcn * 4;
  dsp->srcn = dsp->ram[(ch << 4) | 4];
}

static void dsp_v2(Dsp* dsp, int ch) {
  DspChannel* c = &dsp->channel[ch];
  uint16_t adr = dsp->dirAdr + (c->startDelay == 0 ? 2 : 0); // start of the sample, or where it loops
  dsp->nextAdr = dsp->apu->ram[adr] | (dsp->apu->ram[(adr + 1) & 0xffff] << 8);
  uint8_t adsr = dsp->ram[(ch << 4) | 5];
  c->adsrRates[0] = (adsr & 0xf) * 2 + 1;
  c->adsrRates[1] = ((adsr & 0x70) >> 4) * 2 + 16;
  c->useGain = (adsr & 0x80) == 0;
  dsp->pitch = dsp->ram[(ch << 4) | 2];
}

static void dsp_v3a(Dsp* dsp, int ch) {
  dsp->pitch |= (dsp->ram[(ch << 4) | 3] & 0x3f) << 8;
}

static void dsp_v3b(Dsp* dsp, int ch) {
  DspChannel* c = &dsp->channel[ch];
  dsp->brrHeader = dsp->apu->ram[c->decodeOffset];
  dsp->brrByte = dsp->apu->ram[(c->decodeOffset + c->blockOffset) & 0xffff];
}

static void dsp_v3c(Dsp* dsp, int ch) {
  DspChannel* c = &dsp->channel[ch];
  // pitch modulation by the voice before (never voice 0)
  if(dsp->pmon & (1 << ch)) {
    dsp->pitch += ((dsp->output >> 5) * dsp->pitch) >> 10;
  }
  // handle starting of sample
  if(c->startDelay > 0) {
    if(c->startDelay == 5) {
      // first keyed on
      c->decodeOffset = dsp->nextAdr;
      c->blockOffset = 1;
      c->bufferOffset = 0;
      dsp->brrHeader = 0;
    }
    c->gain = 0;
    c->preclampGain = 0;
    c->startDelay--;
    c->pitchCounter = 0;
    if(c->startDelay > 0 && c->startDelay < 4) {
      c->pitchCounter = 0x4000;
    }
    dsp->pitch = 0;
  }
  // get sample
  int sample = 0;
  if(dsp->non & (1 << ch)) {
    sample = clip16(dsp->noiseSample * 2);
  } else {
    sample = dsp_getSample(dsp, ch);
  }
  sample = ((sample * c->gain) >> 11) & ~1;
  dsp->output = sample;
  c->envxOut = c->gain >> 4;
  // handle reset and release
  if((dsp->flg & 0x80) || (dsp->brrHeader & 0x03) == 1) {
    c->adsrState = 3; // go to release
    c->gain = 0;
  }
  // handle keyon/keyoff, as latched in step 30 of every other sample
  if(dsp->everyOther) {
    if(dsp->koff & (1 << ch)) {
      c->adsrState = 3; // go to release
    }
    if(dsp->kon & (1 << ch)) {
      c->startDelay = 5;
      c->adsrState = 0; // go to attack
    }
  }
  // handle envelope
  if(c->startDelay == 0) {
    dsp_handleGain(dsp, ch);
  }
}

static void dsp_v4(Dsp* dsp, int ch) {
  DspChannel* c = &dsp->channel[ch];
  // decode new brr samples if needed and update offsets
  dsp->looped = 0;
  if(c->pitchCounter >= 0x4000) {
    dsp_decodeBrr(dsp, ch);
    if(c->blockOffset >= 7) {
      if(dsp->brrHeader & 0x1) {
        c->decodeOffset = dsp->nextAdr;
        dsp->looped = 1 << ch;
      } else {
        c->decodeOffset += 9;
      }
      c->blockOffset = 1;
    } else {
      c->blockOffset += 2;
    }
  }
  // update pitch counter
  c->pitchCounter &= 0x3fff;
  c->pitchCounter += dsp->pitch;
  if(c->pitchCounter > 0x7fff) c->pitchCounter = 0x7fff;
  // output left
  int amp = (dsp->output * c->volumeL) >> 7;
  dsp->sampleOutL = clamp16(dsp->sampleOutL + amp);
  if(dsp->eon & (1 << ch)) dsp->echoOutL = clamp16(dsp->echoOutL + amp);
}

static void dsp_v5(Dsp* dsp, int ch) {
  DspChannel* c = &dsp->channel[ch];
  // output right
  int amp = (dsp->output * c->volumeR) >> 7;
  dsp->sampleOutR = clamp16(dsp->sampleOutR + amp);
  if(dsp->eon & (1 << ch)) dsp->echoOutR = clamp16(dsp->echoOutR + amp);
  // ENDx as it will be written two steps later
  dsp->endxBuf = dsp->ram[0x7c] | dsp->looped;
  if(c->startDelay == 5) dsp->endxBuf &= ~(1 << ch);
}

static void dsp_v6(Dsp* dsp, int ch) {
  dsp->outxBuf = dsp->output >> 8;
}

static void dsp_v7(Dsp* dsp, int ch) {
  dsp->ram[0x7c] = dsp->endxBuf;
  dsp->envxBuf = dsp->channel[ch].envxOut;
}

static void dsp_v8(Dsp* dsp, int ch) {
  dsp->ram[(ch << 4) | 9] = dsp->outxBuf;
}

static void dsp_v9(Dsp* dsp, int ch) {
  dsp->ram[(ch << 4) | 8] = dsp->envxBuf;
}

// ---- the echo

static int dsp_firTap(Dsp* dsp, int16_t* buffer, int i) {
  return (buffer[(dsp->firBufferIndex + i + 1) & 0x7] * dsp->firValues[i]) >> 6;
}

static void dsp_echoRead(Dsp* dsp, int16_t* buffer, int offset) {
  uint16_t adr = dsp->echoAdr + offset;
  int16_t ramSample = dsp->apu->ram[adr] | (dsp->apu->ram[(adr + 1) & 0xffff] << 8);
  buffer[dsp->firBufferIndex] = ramSample >> 1;
}

static void dsp_echoWrite(Dsp* dsp, int value, int offset) {
  if(dsp->echoWrites) {
    uint16_t adr = dsp->echoAdr + offset;
    dsp->apu->ram[adr] = value & 0xff;
    dsp->apu->ram[(adr + 1) & 0xffff] = value >> 8;
  }
}

static void dsp_echo22(Dsp* dsp) {
  dsp->firBufferIndex = (dsp->firBufferIndex + 1) & 0x7;
  dsp->echoAdr = (dsp->esa << 8) + dsp->echoBufferIndex;
  dsp_echoRead(dsp, dsp->firBufferL, 0);
  dsp->firSumL = dsp_firTap(dsp, dsp->firBufferL, 0);
  dsp->firSumR = dsp_firTap(dsp, dsp->firBufferR, 0);
}

static void dsp_echo23(Dsp* dsp) {
  dsp->firSumL += dsp_firTap(dsp, dsp->firBufferL, 1) + dsp_firTap(dsp, dsp->firBufferL, 2);
  dsp->firSumR += dsp_firTap(dsp, dsp->firBufferR, 1) + dsp_firTap(dsp, dsp->firBufferR, 2);
  dsp_echoRead(dsp, dsp->firBufferR, 2);
}

static void dsp_echo24(Dsp* dsp) {
  dsp->firSumL += dsp_firTap(dsp, dsp->firBufferL, 3) + dsp_firTap(dsp, dsp->firBufferL, 4) + dsp_firTap(dsp, dsp->firBufferL, 5);
  dsp->firSumR += dsp_firTap(dsp, dsp->firBufferR, 3) + dsp_firTap(dsp, dsp->firBufferR, 4) + dsp_firTap(dsp, dsp->firBufferR, 5);
}

static void dsp_echo25(Dsp* dsp) {
  // clip to 16-bit before last addition
  int sumL = clip16(dsp->firSumL + dsp_firTap(dsp, dsp->firBufferL, 6)) + dsp_firTap(dsp, dsp->firBufferL, 7);
  int sumR = clip16(dsp->firSumR + dsp_firTap(dsp, dsp->firBufferR, 6)) + dsp_firTap(dsp, dsp->firBufferR, 7);
  dsp->echoInL = clamp16(sumL) & ~1;
  dsp->echoInR = clamp16(sumR) & ~1;
}

static void dsp_echo26(Dsp* dsp) {
  // apply master volume and modify output with sum: left
  dsp->mainL = clamp16(((dsp->sampleOutL * dsp->masterVolumeL) >> 7) + ((dsp->echoInL * dsp->echoVolumeL) >> 7));
  dsp->sampleOutL = 0;
  // what goes into the buffer, both sides
  dsp->echoWriteL = clamp16(dsp->echoOutL + clip16((dsp->echoInL * dsp->feedbackVolume) >> 7)) & ~1;
  dsp->echoWriteR = clamp16(dsp->echoOutR + clip16((dsp->echoInR * dsp->feedbackVolume) >> 7)) & ~1;
}

static void dsp_echo27(Dsp* dsp) {
  int outL = dsp->mainL;
  int outR = clamp16(((dsp->sampleOutR * dsp->masterVolumeR) >> 7) + ((dsp->echoInR * dsp->echoVolumeR) >> 7));
  dsp->sampleOutR = 0;
  // handle mute flag
  if(dsp->flg & 0x40) {
    outL = 0;
    outR = 0;
  }
  // put final sample in the samplebuffer
  dsp->sampleBuffer[(dsp->sampleOffset & 0x3ff) * 2] = outL;
  dsp->sampleBuffer[(dsp->sampleOffset++ & 0x3ff) * 2 + 1] = outR;
}

static void dsp_echo29(Dsp* dsp) {
  dsp->esa = dsp->ram[0x6d];
  // handle indexes
  if(dsp->echoBufferIndex == 0) {
    dsp->echoLength = dsp->echoDelay * 4;
  }
  dsp->echoBufferIndex += 4;
  if(dsp->echoBufferIndex >= dsp->echoLength) {
    dsp->echoBufferIndex = 0;
  }
  dsp_echoWrite(dsp, dsp->echoWriteL, 0);
  dsp->echoOutL = 0;
  dsp->echoWrites = (dsp->flg & 0x20) == 0;  // asked again for the right side
}

static void dsp_echo30(Dsp* dsp) {
  dsp_echoWrite(dsp, dsp->echoWriteR, 2);
  dsp->echoOutR = 0;
}

// one step of the 32 of a sample: one cycle of the sound CPU
void dsp_cycle(Dsp* dsp) {
  switch(dsp->step) {
    case  0: dsp_v5(dsp, 0); dsp_v2(dsp, 1); break;
    case  1: dsp_v6(dsp, 0); dsp_v3a(dsp, 1); dsp_v3b(dsp, 1); dsp_v3c(dsp, 1); break;
    case  2: dsp_v7(dsp, 0); dsp_v4(dsp, 1); dsp_v1(dsp, 3); break;
    case  3: dsp_v8(dsp, 0); dsp_v5(dsp, 1); dsp_v2(dsp, 2); break;
    case  4: dsp_v9(dsp, 0); dsp_v6(dsp, 1); dsp_v3a(dsp, 2); dsp_v3b(dsp, 2); dsp_v3c(dsp, 2); break;
    case  5: dsp_v7(dsp, 1); dsp_v4(dsp, 2); dsp_v1(dsp, 4); break;
    case  6: dsp_v8(dsp, 1); dsp_v5(dsp, 2); dsp_v2(dsp, 3); break;
    case  7: dsp_v9(dsp, 1); dsp_v6(dsp, 2); dsp_v3a(dsp, 3); dsp_v3b(dsp, 3); dsp_v3c(dsp, 3); break;
    case  8: dsp_v7(dsp, 2); dsp_v4(dsp, 3); dsp_v1(dsp, 5); break;
    case  9: dsp_v8(dsp, 2); dsp_v5(dsp, 3); dsp_v2(dsp, 4); break;
    case 10: dsp_v9(dsp, 2); dsp_v6(dsp, 3); dsp_v3a(dsp, 4); dsp_v3b(dsp, 4); dsp_v3c(dsp, 4); break;
    case 11: dsp_v7(dsp, 3); dsp_v4(dsp, 4); dsp_v1(dsp, 6); break;
    case 12: dsp_v8(dsp, 3); dsp_v5(dsp, 4); dsp_v2(dsp, 5); break;
    case 13: dsp_v9(dsp, 3); dsp_v6(dsp, 4); dsp_v3a(dsp, 5); dsp_v3b(dsp, 5); dsp_v3c(dsp, 5); break;
    case 14: dsp_v7(dsp, 4); dsp_v4(dsp, 5); dsp_v1(dsp, 7); break;
    case 15: dsp_v8(dsp, 4); dsp_v5(dsp, 5); dsp_v2(dsp, 6); break;
    case 16: dsp_v9(dsp, 4); dsp_v6(dsp, 5); dsp_v3a(dsp, 6); dsp_v3b(dsp, 6); dsp_v3c(dsp, 6); break;
    case 17: dsp_v1(dsp, 0); dsp_v7(dsp, 5); dsp_v4(dsp, 6); break;
    case 18: dsp_v8(dsp, 5); dsp_v5(dsp, 6); dsp_v2(dsp, 7); break;
    case 19: dsp_v9(dsp, 5); dsp_v6(dsp, 6); dsp_v3a(dsp, 7); dsp_v3b(dsp, 7); dsp_v3c(dsp, 7); break;
    case 20: dsp_v1(dsp, 1); dsp_v7(dsp, 6); dsp_v4(dsp, 7); break;
    case 21: dsp_v8(dsp, 6); dsp_v5(dsp, 7); dsp_v2(dsp, 0); break;
    case 22: dsp_v3a(dsp, 0); dsp_v9(dsp, 6); dsp_v6(dsp, 7); dsp_echo22(dsp); break;
    case 23: dsp_v7(dsp, 7); dsp_echo23(dsp); break;
    case 24: dsp_v8(dsp, 7); dsp_echo24(dsp); break;
    case 25: dsp_v3b(dsp, 0); dsp_v9(dsp, 7); dsp_echo25(dsp); break;
    case 26: dsp_echo26(dsp); break;
    case 27: dsp->pmon = dsp->ram[0x2d] & 0xfe; dsp_echo27(dsp); break;
    case 28:
      dsp->non = dsp->ram[0x3d];
      dsp->eon = dsp->ram[0x4d];
      dsp->dir = dsp->ram[0x5d];
      dsp->echoWrites = (dsp->flg & 0x20) == 0;
      break;
    case 29:
      dsp->everyOther = !dsp->everyOther;
      if(dsp->everyOther) dsp->newKon &= ~dsp->kon;   // what was taken two samples ago is done
      dsp_echo29(dsp);
      break;
    case 30:
      if(dsp->everyOther) {
        dsp->kon = dsp->newKon;
        dsp->koff = dsp->ram[0x5c];
      }
      dsp->counter = dsp->counter == 0 ? 30720 - 1 : dsp->counter - 1;
      dsp_handleNoise(dsp);
      dsp_v3c(dsp, 0);
      dsp_echo30(dsp);
      break;
    case 31: dsp_v4(dsp, 0); dsp_v1(dsp, 2); break;
  }
  dsp->step = (dsp->step + 1) & 31;
}

static void dsp_handleGain(Dsp* dsp, int ch) {
  int newGain = dsp->channel[ch].gain;
  int rate = 0;
  // handle gain mode
  if(dsp->channel[ch].adsrState == 3) { // release
    rate = 31;
    newGain -= 8;
  } else {
    if(!dsp->channel[ch].useGain) {
      rate = dsp->channel[ch].adsrRates[dsp->channel[ch].adsrState];
      switch(dsp->channel[ch].adsrState) {
        case 0: newGain += rate == 31 ? 1024 : 32; break; // attack
        case 1: newGain -= ((newGain - 1) >> 8) + 1; break; // decay
        case 2: newGain -= ((newGain - 1) >> 8) + 1; break; // sustain
      }
    } else {
      if(!dsp->channel[ch].directGain) {
        rate = dsp->channel[ch].adsrRates[3];
        switch(dsp->channel[ch].gainMode) {
          case 0: newGain -= 32; break; // linear decrease
          case 1: newGain -= ((newGain - 1) >> 8) + 1; break; // exponential decrease
          case 2: newGain += 32; break; // linear increase
          case 3: newGain += (dsp->channel[ch].preclampGain < 0x600) ? 32 : 8; break; // bent increase
        }
      } else { // direct gain
        rate = 31;
        newGain = dsp->channel[ch].gainValue;
      }
    }
  }
  // use sustain level according to mode
  int sustainLevel = dsp->channel[ch].useGain ? dsp->channel[ch].gainSustainLevel : dsp->channel[ch].sustainLevel;
  if(dsp->channel[ch].adsrState == 1 && (newGain >> 8) == sustainLevel) {
    dsp->channel[ch].adsrState = 2; // go to sustain
  }
  // store pre-clamped gain (for bent increase)
  dsp->channel[ch].preclampGain = newGain & 0xffff;
  // clamp gain
  if(newGain < 0 || newGain > 0x7ff) {
    newGain = newGain < 0 ? 0 : 0x7ff;
    if(dsp->channel[ch].adsrState == 0) {
      dsp->channel[ch].adsrState = 1; // go to decay
    }
  }
  // store new value
  if(dsp_checkCounter(dsp, rate)) dsp->channel[ch].gain = newGain;
}

static int16_t dsp_getSample(Dsp* dsp, int ch) {
  int pos = (dsp->channel[ch].pitchCounter >> 12) + dsp->channel[ch].bufferOffset;
  int offset = (dsp->channel[ch].pitchCounter >> 4) & 0xff;
  int16_t news = dsp->channel[ch].decodeBuffer[(pos + 3) % 12];
  int16_t olds = dsp->channel[ch].decodeBuffer[(pos + 2) % 12];
  int16_t olders = dsp->channel[ch].decodeBuffer[(pos + 1) % 12];
  int16_t oldests = dsp->channel[ch].decodeBuffer[pos % 12];
  int out = (gaussValues[0xff - offset] * oldests) >> 11;
  out += (gaussValues[0x1ff - offset] * olders) >> 11;
  out += (gaussValues[0x100 + offset] * olds) >> 11;
  out = clip16(out) + ((gaussValues[offset] * news) >> 11);
  return clamp16(out) & ~1;
}

static void dsp_decodeBrr(Dsp* dsp, int ch) {
  int shift = dsp->brrHeader >> 4;
  int filter = (dsp->brrHeader & 0xc) >> 2;
  int bOff = dsp->channel[ch].bufferOffset;
  int old = dsp->channel[ch].decodeBuffer[bOff == 0 ? 11 : bOff - 1] >> 1;
  int older = dsp->channel[ch].decodeBuffer[bOff == 0 ? 10 : bOff - 2] >> 1;
  // the first byte was read in V3b, the second is read now
  uint8_t bytes[2] = { dsp->brrByte, dsp->apu->ram[(dsp->channel[ch].decodeOffset + dsp->channel[ch].blockOffset + 1) & 0xffff] };
  for(int i = 0; i < 4; i++) {
    int s = (i & 1) ? bytes[i >> 1] & 0xf : bytes[i >> 1] >> 4;
    if(s > 7) s -= 16;
    if(shift <= 0xc) {
      s = (s << shift) >> 1;
    } else {
      s = (s >> 3) << 12;
    }
    switch(filter) {
      case 1: s += old + (-old >> 4); break;
      case 2: s += 2 * old + ((3 * -old) >> 5) - older + (older >> 4); break;
      case 3: s += 2 * old + ((13 * -old) >> 6) - older + ((3 * older) >> 4); break;
    }
    dsp->channel[ch].decodeBuffer[bOff + i] = clamp16(s) * 2; // cuts off bit 15
    older = old;
    old = dsp->channel[ch].decodeBuffer[bOff + i] >> 1;
  }
  dsp->channel[ch].bufferOffset += 4;
  if(dsp->channel[ch].bufferOffset >= 12) dsp->channel[ch].bufferOffset = 0;
}

static void dsp_handleNoise(Dsp* dsp) {
  if(dsp_checkCounter(dsp, dsp->noiseRate)) {
    int bit = (dsp->noiseSample & 1) ^ ((dsp->noiseSample >> 1) & 1);
    dsp->noiseSample = ((dsp->noiseSample >> 1) & 0x3fff) | (bit << 14);
  }
}

uint8_t dsp_read(Dsp* dsp, uint8_t adr) {
  return dsp->ram[adr];
}

void dsp_write(Dsp* dsp, uint8_t adr, uint8_t val) {
  int ch = adr >> 4;
  switch(adr) {
    case 0x00: case 0x10: case 0x20: case 0x30: case 0x40: case 0x50: case 0x60: case 0x70: {
      dsp->channel[ch].volumeL = val;
      break;
    }
    case 0x01: case 0x11: case 0x21: case 0x31: case 0x41: case 0x51: case 0x61: case 0x71: {
      dsp->channel[ch].volumeR = val;
      break;
    }
    case 0x06: case 0x16: case 0x26: case 0x36: case 0x46: case 0x56: case 0x66: case 0x76: {
      dsp->channel[ch].adsrRates[2] = val & 0x1f;
      dsp->channel[ch].sustainLevel = (val & 0xe0) >> 5;
      break;
    }
    case 0x07: case 0x17: case 0x27: case 0x37: case 0x47: case 0x57: case 0x67: case 0x77: {
      dsp->channel[ch].directGain = (val & 0x80) == 0;
      dsp->channel[ch].gainMode = (val & 0x60) >> 5;
      dsp->channel[ch].adsrRates[3] = val & 0x1f;
      dsp->channel[ch].gainValue = (val & 0x7f) * 16;
      dsp->channel[ch].gainSustainLevel = (val & 0xe0) >> 5;
      break;
    }
    case 0x0c: {
      dsp->masterVolumeL = val;
      break;
    }
    case 0x1c: {
      dsp->masterVolumeR = val;
      break;
    }
    case 0x2c: {
      dsp->echoVolumeL = val;
      break;
    }
    case 0x3c: {
      dsp->echoVolumeR = val;
      break;
    }
    case 0x4c: {
      dsp->newKon = val;
      break;
    }
    case 0x6c: {
      dsp->flg = val;
      dsp->noiseRate = val & 0x1f;
      break;
    }
    case 0x7c: {
      val = 0; // any write clears ENDx
      dsp->endxBuf = 0;
      break;
    }
    case 0x0d: {
      dsp->feedbackVolume = val;
      break;
    }
    case 0x7d: {
      dsp->echoDelay = (val & 0xf) * 512; // 2048-byte steps, stereo sample is 4 bytes
      break;
    }
    case 0x0f: case 0x1f: case 0x2f: case 0x3f: case 0x4f: case 0x5f: case 0x6f: case 0x7f: {
      dsp->firValues[ch] = val;
      break;
    }
  }
  dsp->ram[adr] = val;
}

void dsp_getSamples(Dsp* dsp, int16_t* sampleData, int samplesPerFrame) {
  // resample from 534 / 641 samples per frame to wanted value
  float wantedSamples = (dsp->apu->snes->palTiming ? 641.0 : 534.0);
  double adder = wantedSamples / samplesPerFrame;
  double location = dsp->sampleOffset - wantedSamples;
  for(int i = 0; i < samplesPerFrame; i++) {
    sampleData[i * 2] = dsp->sampleBuffer[(((int) location) & 0x3ff) * 2];
    sampleData[i * 2 + 1] = dsp->sampleBuffer[(((int) location) & 0x3ff) * 2 + 1];
    location += adder;
  }
}
