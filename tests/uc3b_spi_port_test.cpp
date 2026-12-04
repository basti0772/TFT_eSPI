// MIT, UC3Bduino contributors. Compile with the UC3Bduino core include paths.
#include <assert.h>
#include <stdio.h>
#include <vector>
#include <SPI.h>
static std::vector<uint8_t> wireBytes;
static bool active;
static uint8_t error;
static unsigned int failAt;
static bool dmaReady, dmaPending;
static const uint8_t *dmaData;
static size_t dmaLength;
bool uc3b_spi_dma_begin(void) { dmaReady=true; return true; }
bool uc3b_spi_dma_buffer_valid(const void *p,size_t n) { return !n || (p && n<=65535); }
bool uc3b_spi_dma_transfer(const void *p,size_t n) {
  assert(dmaReady && !dmaPending && n<=1024);
  dmaData=(const uint8_t*)p; dmaLength=n; dmaPending=true; return true;
}
bool uc3b_spi_dma_busy(void) { return dmaPending; }
bool uc3b_spi_dma_queue(const void *p,size_t n) { return !dmaPending && uc3b_spi_dma_transfer(p,n); }
uint32_t uc3b_spi_dma_released_buffers(void) { return dmaPending?0:1; }
bool uc3b_spi_dma_wait(uint32_t) {
  if (dmaPending) wireBytes.insert(wireBytes.end(),dmaData,dmaData+dmaLength);
  dmaPending=false; return true;
}
void uc3b_spi_dma_end(void) { assert(!dmaPending); dmaReady=false; }
bool uc3b_spi_begin(void) { active=true; error=0; return true; }
void uc3b_spi_end(void) { active=false; }
bool uc3b_spi_active(void) { return active; }
uint8_t uc3b_spi_error(void) { return error; }
void uc3b_spi_clear_error(void) { error=0; }
uint32_t uc3b_spi_clock_hz(void) { return 1000000; }
bool uc3b_spi_loopback(bool) { return true; }
bool uc3b_spi_configure(uint32_t, bool, uint8_t) { return active; }
bool uc3b_spi_transfer(uint8_t value,uint8_t *rx) {
  wireBytes.push_back(value); *rx=0;
  if (failAt && wireBytes.size()==failAt) { error=UC3B_SPI_TIMEOUT; return false; }
  return true;
}
class TFT_eSPI {
public:
  void pushBlock(uint16_t,uint32_t);
  void pushPixels(const void*,uint32_t);
  bool setSPIFrequency(uint32_t);
  bool _swapBytes,locked,inTransaction;
  uint32_t uc3bFrequency;
  uint8_t uc3bDMAError;
  bool DMA_Enabled, _vpOoB;
  int32_t _vpX,_vpY,_vpW,_vpH,_xDatum,_yDatum;
  int32_t windowX,windowY,windowW,windowH;
  bool initDMA(bool ctrl_cs=false);
  void deInitDMA();
  void dmaWait();
  bool dmaBusy();
  uint8_t lastDMAError();
  void pushPixelsDMA(uint16_t*,uint32_t);
  void pushImageDMA(int32_t,int32_t,int32_t,int32_t,uint16_t*,uint16_t * = 0);
  void setAddrWindow(int32_t x,int32_t y,int32_t w,int32_t h) {
    dmaWait(); windowX=x;windowY=y;windowW=w;windowH=h;
  }
};
#include "../Processors/TFT_eSPI_UC3B.c"
int main(void) {
  SPI.begin(); TFT_eSPI tft={};
  tft.pushBlock(0xf81f,2);
  assert(wireBytes.size()==4 && wireBytes[0]==0xf8 && wireBytes[1]==0x1f && wireBytes[2]==0xf8);
  uint8_t unaligned[5]; uint16_t color=0x1234;
  memcpy(unaligned+1,&color,2);
  wireBytes.clear(); tft._swapBytes=true; tft.pushPixels(unaligned+1,1);
  assert(wireBytes.size()==2 && wireBytes[0]==0x12 && wireBytes[1]==0x34);
  wireBytes.clear(); tft._swapBytes=false; tft.pushPixels(unaligned+1,1);
  assert(wireBytes.size()==2 && wireBytes[0]==0x34 && wireBytes[1]==0x12);
  wireBytes.clear(); tft.pushPixels(unaligned,0); assert(wireBytes.empty());
  tft.locked=true; assert(tft.setSPIFrequency(4000000) && tft.uc3bFrequency==4000000);
  tft.inTransaction=true; assert(!tft.setSPIFrequency(1000000));
  tft.inTransaction=false; assert(!tft.setSPIFrequency(0));
  wireBytes.clear(); failAt=2; tft.pushBlock(0xffff,1000000);
  assert(wireBytes.size()==2 && SPI.lastError()==UC3B_SPI_TIMEOUT);
  failAt=0; SPI.clearError(); wireBytes.clear();
  assert(!tft.initDMA(true) && tft.initDMA());
  uint16_t image[1025];
  for (size_t i=0;i<1025;++i) image[i]=(uint16_t)(0x1000+i);
  tft._swapBytes=true;
  tft.pushPixelsDMA(image,1025);
  assert(tft.dmaBusy() && wireBytes.size()==2048);
  tft.dmaWait(); assert(wireBytes.size()==2050 && wireBytes[0]==0x10 && wireBytes[1]==0);
  assert(wireBytes[2048]==0x14 && wireBytes[2049]==0);
  wireBytes.clear(); tft._swapBytes=false;
  tft.pushPixelsDMA((uint16_t*)(unaligned+1),1); tft.dmaWait();
  assert(wireBytes.size()==2 && wireBytes[0]==0x34 && wireBytes[1]==0x12);
  wireBytes.clear(); tft.pushBlock(0xf81f,1025); tft.dmaWait();
  assert(wireBytes.size()==2050 && wireBytes[0]==0xf8 && wireBytes[2049]==0x1f);
  wireBytes.clear(); tft._swapBytes=true; tft._vpW=240;tft._vpH=320;
  tft.pushImageDMA(-1,0,3,2,image); tft.dmaWait();
  assert(tft.windowX==0 && tft.windowW==2 && tft.windowH==2 && wireBytes.size()==8);
  assert(wireBytes[1]==1 && wireBytes[3]==2 && wireBytes[5]==4 && wireBytes[7]==5);
  wireBytes.clear(); tft._xDatum=10;tft._yDatum=20;
  tft.pushImageDMA(1,2,2,1,image);tft.dmaWait();
  assert(tft.windowX==11 && tft.windowY==22 && wireBytes.size()==4);
  wireBytes.clear(); tft.pushImageDMA(INT32_MAX,0,3,2,image);
  assert(wireBytes.empty() && !tft.dmaBusy());
  tft.pushPixelsDMA(0,1); assert(tft.lastDMAError()==UC3B_SPI_ARGUMENT && !tft.dmaBusy());
  tft.deInitDMA(); assert(!dmaReady && !tft.DMA_Enabled);
  puts("PASS: TFT DMA chunks, RGB565/swap, asynchronous final chunk, clipping/stride/datum, invalid input and release");
  puts("PASS: TFT_eSPI UC3B RGB565, swap modes, unaligned data, clock changes and error stop");
}
