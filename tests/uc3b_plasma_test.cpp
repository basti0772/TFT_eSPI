// MIT, UC3Bduino contributors. Test the actual integer kernel and wire format.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../examples/UC3Bduino/Plasma_DMA/PlasmaEngine.h"
#include "../examples/UC3Bduino/Plasma_DMA/PlasmaText.h"
static uint16_t reference(unsigned int x,unsigned int y,uint8_t phase) {
  unsigned int index=(plasmaSin[(uint8_t)(x+phase)]+plasmaSin[(uint8_t)(2*x-phase)]+
    plasmaSin[(uint8_t)(3*y-phase)]+plasmaSin[(uint8_t)(x+y+3*phase)])>>2;
  unsigned int p=(uint8_t)(index+phase);
  return (uint16_t)(((plasmaSin[p]>>3)<<11)|((plasmaSin[(uint8_t)(p+85)]>>2)<<5)|
                    (plasmaSin[(uint8_t)(p+170)]>>3));
}
int main(void) {
  PlasmaText text;text.number(0);assert(!strcmp(text.get(),"0"));
  text.reset();text.number(UINT32_MAX);assert(!strcmp(text.get(),"4294967295"));
  text.reset();text.hundredths(488);assert(!strcmp(text.get(),"4.88"));
  text.reset();text.milliseconds(123456);assert(!strcmp(text.get(),"123.4ms"));
  for (int i=0;i<1000;++i) text.character('X');assert(strlen(text.get())==63);
  struct GuardedEngine { uint32_t first;PlasmaEngine engine;uint32_t last; } guarded;
  guarded.first=guarded.last=0x5aa5a55aUL;
  uint16_t band[320*8+2];
  guarded.engine.hudLine(0,"FPS 4.88 FRAME 205.0ms");
  guarded.engine.hudLine(1,"RENDER 99.0ms WAIT 99.0ms");
  guarded.engine.hudLine(2,"DMA 750 kB/s SPI 6MHz");
  guarded.engine.hudLine(3,"ignored");
  char longText[1000];memset(longText,'A',sizeof(longText));longText[999]=0;
  guarded.engine.hudLine(0,longText);
  for (unsigned int phase=0;phase<256;++phase) {
    guarded.engine.prepare((uint8_t)phase);
    for (unsigned int y=24;y<240;y+=8) {
      band[0]=band[320*8+1]=0xa55a;
      assert(guarded.engine.render(band+1,y,8));
      assert(band[0]==0xa55a && band[320*8+1]==0xa55a);
      for (unsigned int row=0;row<8;++row) for (unsigned int x=0;x<320;++x) {
        uint16_t expected=reference(x,y+row,(uint8_t)phase);
        const uint8_t *wire=(const uint8_t*)&band[1+row*320+x];
        assert(wire[0]==(expected>>8) && wire[1]==(expected&255));
      }
    }
  }
  assert(guarded.engine.render(band+1,0,8));
  assert(!guarded.engine.render(0,0,8));
  assert(!guarded.engine.render(band+1,0,9));
  assert(!guarded.engine.render(band+1,239,2));
  assert(!guarded.engine.render(band+1,241,0));
  assert(guarded.engine.render(band+1,240,0));
  assert(guarded.first==0x5aa5a55aUL && guarded.last==0x5aa5a55aUL);
  puts("PASS: all 256 plasma phases/pixels, LUT bounds, RGB565 wire bytes, HUD clipping and buffer guards");
}
