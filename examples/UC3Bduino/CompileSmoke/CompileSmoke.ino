#include <TFT_eSPI.h>
TFT_eSPI tft;
String label("UC3Bduino");
void setup() {
  tft.init(); tft.fillScreen(TFT_BLACK); tft.drawPixel(1,1,TFT_RED);
  tft.drawLine(0,0,100,100,TFT_GREEN); tft.drawString(label,10,10);
  tft.setCursor(10,30); tft.print("Print dispatch");
  setup_t settings; tft.getSetup(settings);
}
void loop() { }
