// TFT_eSPI UC3B reference test, MIT, UC3Bduino contributors.
#include <TFT_eSPI.h>
#ifndef UC3B_BUILD_ID
#define UC3B_BUILD_ID "stage2"
#endif
TFT_eSPI tft;
static unsigned long lastFrame, lastLed;
static bool led;

static void benchmark(uint32_t hz) {
  tft.setSPIFrequency(hz);
  unsigned long begin = micros(); tft.fillScreen(TFT_BLACK);
  unsigned long fill = micros()-begin;
  begin = micros();
  for (int i=0; i<1000; ++i) tft.drawPixel(i%240,i/240,TFT_WHITE);
  unsigned long pixels = micros()-begin;
  begin = micros();
  for (int i=0; i<100; ++i) tft.fillRect((i*13)%220,(i*17)%280,20,20,(uint16_t)(i*601));
  unsigned long rects = micros()-begin;
  begin = micros(); tft.drawString("Hello UC3Bduino",10,100);
  unsigned long text = micros()-begin;
  if (SerialUSB) {
    SerialUSB.print("requested Hz: "); SerialUSB.println((unsigned long)hz);
    SerialUSB.print("calculated Hz: "); SerialUSB.println((unsigned long)SPI.clockHz());
    SerialUSB.print("fillScreen us: "); SerialUSB.println(fill);
    SerialUSB.print("1000 pixels us: "); SerialUSB.println(pixels);
    SerialUSB.print("100 rectangles us: "); SerialUSB.println(rects);
    SerialUSB.print("text us: "); SerialUSB.println(text);
  }
}
static void pattern() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE,TFT_BLACK); tft.setTextSize(2);
  tft.drawString("UC3Bduino",10,10); tft.drawString("AT32UC3B0256",10,30);
  tft.setTextSize(1); tft.drawString("TFT_eSPI hardware SPI",10,55);
  tft.fillRect(10,85,60,35,TFT_RED); tft.fillRect(90,85,60,35,TFT_GREEN);
  tft.fillRect(170,85,60,35,TFT_BLUE); tft.drawRect(5,80,230,50,TFT_WHITE);
  tft.drawLine(10,140,230,190,TFT_YELLOW); tft.drawLine(10,190,230,140,TFT_MAGENTA);
  tft.drawCircle(120,165,25,TFT_CYAN);
}
void setup() {
  pinMode(LED_BUILTIN,OUTPUT); digitalWrite(LED_BUILTIN,LED_BUILTIN_OFF);
  const uint8_t selects[] = { A3,A5,A6,A7 };
  for (unsigned int i=0; i<sizeof(selects); ++i) { pinMode(selects[i],OUTPUT); digitalWrite(selects[i],HIGH); }
  SerialUSB.begin();
  tft.init(); tft.setRotation(UC3B_TFT_ROTATION);
  const uint16_t colors[] = { TFT_RED,TFT_GREEN,TFT_BLUE,TFT_BLACK };
  for (unsigned int i=0; i<4; ++i) { tft.fillScreen(colors[i]); delay(700); }
  pattern(); delay(1000);
  const uint32_t rates[] = { 1000000UL,4000000UL,8000000UL,12000000UL };
  for (unsigned int i=0; i<4 && !SPI.lastError(); ++i) benchmark(rates[i]);
  tft.setSPIFrequency(4000000UL); pattern();
  lastFrame = lastLed = millis();
}
void loop() {
  unsigned long now = millis();
  if ((unsigned long)(now-lastLed)>=500) {
    led=!led; lastLed=now; digitalWrite(LED_BUILTIN,led?LED_BUILTIN_ON:LED_BUILTIN_OFF);
  }
  if ((unsigned long)(now-lastFrame)<200) return;
  lastFrame=now;
  if (SPI.lastError()) {
    if (SerialUSB) { SerialUSB.print("TFT_eSPI SPI failure: "); SerialUSB.println((unsigned int)SPI.lastError()); }
    return;
  }
  tft.fillRect(10,250,220,35,TFT_BLACK); tft.setTextSize(2);
  tft.drawNumber(now,10,250);
  if (SerialUSB) {
    SerialUSB.print("TFT_eSPI build: "); SerialUSB.println(UC3B_BUILD_ID);
    SerialUSB.print("TFT_eSPI alive ms: "); SerialUSB.println(now);
    SerialUSB.print("SPI error: "); SerialUSB.println((unsigned int)SPI.lastError());
  }
}
