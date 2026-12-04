// MIT, UC3Bduino contributors. 320x240 RGB565, zero-copy DMA ping-pong.
#include <TFT_eSPI.h>
#include "PlasmaEngine.h"
#include "PlasmaText.h"
#if !defined(ARDUINO_ARCH_UC3B) || !defined(SPI_HAS_DMA_RELOAD)
#error "Requires UC3Bduino with queueDMA/dmaReleasedBuffers and the UC3B TFT_eSPI fork"
#endif
#if F_CPU != 12000000UL || UC3BDUINO_SPI_ROUTE != 0
#error "Reference assembly: confirmed 12-MHz crystal and SPI route 0"
#endif
#if TFT_CS != SS || TFT_DC != A0 || TFT_RST != A1
#error "Reference TFT wiring: CS PA16/SS, DC PA03/A0, RESET PA04/A1"
#endif
#ifndef PLASMA_BUILD_ID
#define PLASMA_BUILD_ID "development"
#endif

TFT_eSPI tft;
static PlasmaEngine plasma;
static uint16_t banks[2][PlasmaEngine::Width*PlasmaEngine::BandRows] __attribute__((aligned(4)));
static uint32_t tickets[2],submitted;
static bool used[2],ready,led;
static uint8_t phase;
static uint32_t carryRender,windowStart,frames,totalFrames,renderSum,waitSum,streamSum,lastLed;
static uint32_t fps100,renderAverage,waitAverage,frameAverage,kilobytesPerSecond;
static uint32_t hudGeneration=1,hudDrawn;

static bool waitBank(unsigned int bank) {
  if (!used[bank]) return true;
  uint32_t start=micros(),polls=100000;
  while ((int32_t)(SPI.dmaReleasedBuffers()-tickets[bank])<0) {
    if (SPI.lastError() || !--polls || (uint32_t)(micros()-start)>200000UL) return false;
  }
  return !SPI.lastError();
}
static bool submit(unsigned int bank) {
  if (!SPI.queueDMA(banks[bank],sizeof(banks[bank]))) return false;
  tickets[bank]=++submitted;used[bank]=true;return true;
}
static void makeHud() {
  if (hudDrawn==hudGeneration) return;
  hudDrawn=hudGeneration;
  PlasmaText line;
  line.text("FPS ");line.hundredths(fps100);line.text("  FRAME ");line.milliseconds(frameAverage);
  plasma.hudLine(0,line.get());line.reset();
  line.text("RENDER ");line.milliseconds(renderAverage);line.text("  WAIT ");line.milliseconds(waitAverage);
  plasma.hudLine(1,line.get());line.reset();
  line.text("DMA ");line.number(kilobytesPerSecond);line.text(" kB/s  SPI 6MHz");
  plasma.hudLine(2,line.get());
}
static uint32_t prepareHead() {
  uint32_t begin=micros();
  makeHud();plasma.prepare(phase);(void)plasma.render(banks[0],0,PlasmaEngine::BandRows);
  return micros()-begin;
}
static void fail() {
  ready=false;SPI.end(); // Bounded cancellation before any source can be reused.
  tft.endWrite();
}
void setup() {
  pinMode(LED_BUILTIN,OUTPUT);digitalWrite(LED_BUILTIN,LED_BUILTIN_OFF);
  const uint8_t selects[]={A3,A5,A6,A7};
  for (unsigned int i=0;i<sizeof(selects);++i) {pinMode(selects[i],OUTPUT);digitalWrite(selects[i],HIGH);}
  SerialUSB.begin();tft.init();tft.setRotation(1);
  if (!tft.setSPIFrequency(6000000UL) || !tft.initDMA()) return;
  carryRender=prepareHead();windowStart=micros();ready=true;
}
void loop() {
  if (!ready) {
    digitalWrite(LED_BUILTIN,LED_BUILTIN_ON);
    if (SerialUSB) {SerialUSB.print("PLASMA failure SPI/DMA: ");SerialUSB.println((unsigned int)SPI.lastError());}
    delay(500);return;
  }
  uint32_t renderTime=carryRender,waitTime=0;
  tft.startWrite();tft.setAddrWindow(0,0,320,240);
  uint32_t streamStart=micros();
  if (!submit(0)) {fail();return;}
  for (unsigned int stripe=1;stripe<240/PlasmaEngine::BandRows;++stripe) {
    unsigned int bank=stripe&1;
    uint32_t begin=micros();
    if (!waitBank(bank)) {fail();return;}
    waitTime+=micros()-begin;
    begin=micros();
    (void)plasma.render(banks[bank],stripe*PlasmaEngine::BandRows,PlasmaEngine::BandRows);
    renderTime+=micros()-begin;
    if (!submit(bank)) {fail();return;}
  }
  // There are 30 bands: final DMA is bank 1. Prepare next frame in free bank 0
  // while that final band is transmitted; keep CS low and the address window open.
  uint32_t begin=micros();
  if (!waitBank(0)) {fail();return;}
  waitTime+=micros()-begin;
  phase=(uint8_t)(phase+3);carryRender=prepareHead();
  begin=micros();
  if (!SPI.waitDMA(1000)) {fail();return;}
  waitTime+=micros()-begin;
  streamSum+=micros()-streamStart;
  tft.endWrite();
  if (tft.lastDMAError()) {fail();return;}
  ++frames;++totalFrames;renderSum+=renderTime;waitSum+=waitTime;
  uint32_t now=micros(),elapsed=now-windowStart;
  if (elapsed>=1000000UL) {
    fps100=(uint32_t)((uint64_t)frames*100000000UL/elapsed);
    frameAverage=elapsed/frames;renderAverage=renderSum/frames;waitAverage=waitSum/frames;
    kilobytesPerSecond=(uint32_t)((uint64_t)frames*153600UL*1000/streamSum);
    ++hudGeneration;
    if (SerialUSB) {
      SerialUSB.print("Plasma build: ");SerialUSB.println(PLASMA_BUILD_ID);
      SerialUSB.print("frames: ");SerialUSB.print((unsigned long)totalFrames);
      SerialUSB.print(" fps100: ");SerialUSB.print((unsigned long)fps100);
      SerialUSB.print(" render_us: ");SerialUSB.print((unsigned long)renderAverage);
      SerialUSB.print(" wait_us: ");SerialUSB.print((unsigned long)waitAverage);
      SerialUSB.print(" frame_us: ");SerialUSB.print((unsigned long)frameAverage);
      SerialUSB.print(" DMA_kBps: ");SerialUSB.print((unsigned long)kilobytesPerSecond);
      SerialUSB.print(" SPI_Hz: ");SerialUSB.print((unsigned long)SPI.clockHz());
      SerialUSB.print(" error: ");SerialUSB.println((unsigned int)SPI.lastError());
    }
    frames=renderSum=waitSum=streamSum=0;windowStart=now;
  }
  if ((uint32_t)(millis()-lastLed)>=500) {
    lastLed=millis();led=!led;digitalWrite(LED_BUILTIN,led?LED_BUILTIN_ON:LED_BUILTIN_OFF);
  }
}
