// MIT, UC3Bduino contributors. Compile with the UC3Bduino core include paths.
#include <assert.h>
#include <stdio.h>
#include <vector>
#include <SPI.h>
static std::vector<uint8_t> wireBytes;
static bool active;
static uint8_t error;
static unsigned int failAt;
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
  puts("PASS: TFT_eSPI UC3B RGB565, swap modes, unaligned data, clock changes and error stop");
}
