// MIT, UC3Bduino contributors. Integer-only streaming plasma, C++98.
#ifndef UC3B_PLASMA_ENGINE_H
#define UC3B_PLASMA_ENGINE_H
#include <stdint.h>
#include <string.h>
#include "PlasmaLUT.h"
#ifndef PROGMEM
#define PLASMA_LOCAL_PROGMEM
#define PROGMEM
#endif
// Reuse the library's original Adafruit 5x7 font, preserving its notices.
#include <Fonts/glcdfont.c>
#ifdef PLASMA_LOCAL_PROGMEM
#undef PROGMEM
#undef PLASMA_LOCAL_PROGMEM
#endif

class PlasmaEngine {
public:
  enum { Width=320, Height=240, BandRows=8, HudRows=24 };
  PlasmaEngine() { memset(hud_,0,sizeof(hud_)); }
  static uint16_t wireWord(uint16_t rgb) {
    const uint16_t endian=0x0102;
    return *(const uint8_t*)&endian==1 ? rgb : (uint16_t)((rgb<<8)|(rgb>>8));
  }
  void prepare(uint8_t phase) {
    for (unsigned int x=0;x<Width;++x)
      xWave_[x]=(uint16_t)(plasmaSin[(uint8_t)(x+phase)]+plasmaSin[(uint8_t)(2*x-phase)]);
    for (unsigned int y=0;y<Height;++y) yWave_[y]=plasmaSin[(uint8_t)(3*y-phase)];
    for (unsigned int d=0;d<Width+Height;++d) diagonal_[d]=plasmaSin[(uint8_t)(d+3*phase)];
    for (unsigned int c=0;c<256;++c) {
      unsigned int p=(uint8_t)(c+phase);
      uint16_t rgb=(uint16_t)(((plasmaSin[p]>>3)<<11) |
                   ((plasmaSin[(uint8_t)(p+85)]>>2)<<5) | (plasmaSin[(uint8_t)(p+170)]>>3));
      palette_[c]=wireWord(rgb);
    }
  }
  void hudLine(unsigned int line,const char *text) {
    if (line>=3 || !text) return;
    memset(hud_+line*8*40,0,8*40);
    unsigned int x=4;
    while (*text && x+5<Width) {
      uint8_t c=(uint8_t)*text++;
      if (c<32 || c>126) c='?';
      for (unsigned int col=0;col<5;++col) {
        uint8_t bits=font[(unsigned int)c*5+col];
        for (unsigned int y=0;y<7;++y)
          if (bits & (1U<<y)) hud_[(line*8+y)*40+((x+col)>>3)]|=(uint8_t)(0x80U>>((x+col)&7));
      }
      x+=6;
    }
  }
  bool render(uint16_t *destination,unsigned int y,unsigned int rows) const {
    if (!destination || rows>BandRows || y>Height || rows>Height-y) return false;
    const uint16_t background=wireWord(0x0842);
    for (unsigned int r=0;r<rows;++r) {
      uint16_t *out=destination+r*Width;
      unsigned int yy=y+r;
      if (yy<HudRows) {
        const uint8_t *mask=hud_+yy*40;
        for (unsigned int b=0;b<40;++b) {
          uint8_t bits=mask[b];
          for (unsigned int k=0;k<8;++k) *out++=(bits & (0x80U>>k))?0xffff:background;
        }
      } else {
        const uint16_t *xx=xWave_;
        const uint8_t *dd=diagonal_+yy;
        uint16_t v=yWave_[yy];
        // Four independent pixels per iteration; no multiplies, modulo or floats.
        for (unsigned int x=0;x<Width;x+=4) {
          out[0]=palette_[(xx[0]+v+dd[0])>>2];
          out[1]=palette_[(xx[1]+v+dd[1])>>2];
          out[2]=palette_[(xx[2]+v+dd[2])>>2];
          out[3]=palette_[(xx[3]+v+dd[3])>>2];
          out+=4;xx+=4;dd+=4;
        }
      }
    }
    return true;
  }
private:
  uint16_t xWave_[Width],palette_[256];
  uint8_t yWave_[Height],diagonal_[Width+Height],hud_[HudRows*40];
};
#endif
