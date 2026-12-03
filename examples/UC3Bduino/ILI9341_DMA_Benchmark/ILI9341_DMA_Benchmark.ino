// UC3Bduino PDCA comparison, MIT, UC3Bduino contributors.
#include <TFT_eSPI.h>
#ifndef UC3B_BUILD_ID
#define UC3B_BUILD_ID "stage3"
#endif
TFT_eSPI tft;
static uint16_t pixels[512]; // 1 KiB caller buffer, plus 1 KiB library staging.
static unsigned long lastFrame,lastLed;
static bool led;
static uint32_t workIterations;

static void check() {
  if (!tft.lastDMAError()) return;
  while (true) {
    digitalWrite(LED_BUILTIN,LED_BUILTIN_ON); delay(100);
    digitalWrite(LED_BUILTIN,LED_BUILTIN_OFF); delay(100);
    if (SerialUSB) {
      uint32_t remaining,status,channel;uc3b_spi_dma_last_fault(&remaining,&status,&channel);
      SerialUSB.print("PDCA remaining: ");SerialUSB.println((unsigned long)remaining);
      SerialUSB.print("SPI status: ");SerialUSB.println((unsigned long)status);
      SerialUSB.print("PDCA diagnostic: ");SerialUSB.println((unsigned long)channel);
      SerialUSB.print("DMA failure: "); SerialUSB.println((unsigned int)tft.lastDMAError());
    }
  }
}
static void report(const char *name,uint32_t elapsed,uint32_t bytes) {
  if (!SerialUSB) return;
  SerialUSB.print(name); SerialUSB.print(" us: "); SerialUSB.print((unsigned long)elapsed);
  SerialUSB.print(" payload B/s: ");
  SerialUSB.println((unsigned long)(elapsed?((uint64_t)bytes*1000000/elapsed):0));
}
static void benchmark(uint32_t hz,bool dma) {
  workIterations=0;
  tft.deInitDMA(); check(); tft.setSPIFrequency(hz);
  if (dma && !tft.initDMA()) { check(); return; }
  if (SerialUSB) {
    SerialUSB.print(dma?"DMA requested Hz: ":"polling requested Hz: "); SerialUSB.println((unsigned long)hz);
  }
  uint32_t start=micros(); tft.fillScreen(TFT_BLACK); tft.dmaWait();
  uint32_t elapsed=micros()-start; check(); report("fill",elapsed,240UL*320*2);
  if (SerialUSB) { SerialUSB.print("calculated Hz: ");SerialUSB.println((unsigned long)SPI.clockHz()); }
  start=micros();
  for (int i=0;i<5;++i) tft.fillRect(20,30,200,200,(uint16_t)(TFT_BLUE+i*301));
  tft.dmaWait(); elapsed=micros()-start; check(); report("5 rectangles",elapsed,5UL*200*200*2);
  tft.setSwapBytes(true); start=micros();
  for (int i=0;i<100;++i) {
    tft.startWrite(); tft.setAddrWindow((i%7)*32,(i%19)*16,32,16);
    if (dma) tft.pushPixelsDMA(pixels,512);
    else tft.pushPixels(pixels,512);
    // Indicative foreground availability, not a CPU utilization percentage.
    if (dma) while (tft.dmaBusy()) { ++workIterations; }
    tft.endWrite(); check();
  }
  report("100 image blocks",micros()-start,100UL*512*2);
  if (SerialUSB) { SerialUSB.print("foreground work iterations: ");SerialUSB.println((unsigned long)workIterations); }
}
void setup() {
  pinMode(LED_BUILTIN,OUTPUT); digitalWrite(LED_BUILTIN,LED_BUILTIN_OFF);
  const uint8_t selects[]={A3,A5,A6,A7};
  for (unsigned int i=0;i<sizeof(selects);++i) { pinMode(selects[i],OUTPUT); digitalWrite(selects[i],HIGH); }
  SerialUSB.begin(); tft.init(); tft.setRotation(UC3B_TFT_ROTATION);
  for (unsigned int i=0;i<512;++i) pixels[i]=(i%32<11)?TFT_RED:((i%32<22)?TFT_GREEN:TFT_BLUE);
  const uint32_t rates[]={1000000UL,4000000UL,8000000UL};
  for (unsigned int i=0;i<3;++i) { benchmark(rates[i],false);benchmark(rates[i],true); }
  tft.deInitDMA();tft.setSPIFrequency(4000000UL);
  if (!tft.initDMA()) { check(); return; }
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE,TFT_BLACK);tft.setTextSize(2);
  tft.drawString("UC3Bduino",10,10);tft.drawString("TFT_eSPI PDCA DMA",10,35);
  tft.fillRect(10,80,60,40,TFT_RED);tft.fillRect(90,80,60,40,TFT_GREEN);tft.fillRect(170,80,60,40,TFT_BLUE);
  tft.startWrite();tft.pushImageDMA(10,150,32,16,pixels);tft.endWrite(); check();
  lastFrame=lastLed=millis();
}
void loop() {
  uint32_t now=millis();
  if ((uint32_t)(now-lastLed)>=500) { led=!led;lastLed=now;digitalWrite(LED_BUILTIN,led?LED_BUILTIN_ON:LED_BUILTIN_OFF); }
  if ((uint32_t)(now-lastFrame)<200) return;
  lastFrame=now;check();tft.fillRect(10,240,220,35,TFT_BLACK);tft.drawNumber(now,10,240);
  if (SerialUSB) {
    SerialUSB.print("TFT_eSPI DMA build: ");SerialUSB.println(UC3B_BUILD_ID);
    SerialUSB.print("alive ms: ");SerialUSB.println((unsigned long)now);
    SerialUSB.print("SPI/DMA error: ");SerialUSB.println((unsigned int)tft.lastDMAError());
  }
}
