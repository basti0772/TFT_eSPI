// UC3Bduino integration, MIT, UC3Bduino contributors.
SPIClass &spi = SPI;
void TFT_eSPI::pushBlock(uint16_t color, uint32_t len)
{
  while (len-- && spi) { spi.transfer16(color); }
}
void TFT_eSPI::pushPixels(const void *data, uint32_t len)
{
  const uint8_t *bytes = (const uint8_t *)data;
  while (len-- && spi) {
    uint16_t color;
    memcpy(&color,bytes,2); bytes += 2;
    if (!_swapBytes) { color = (uint16_t)((color>>8)|(color<<8)); }
    spi.transfer16(color);
  }
}

bool TFT_eSPI::setSPIFrequency(uint32_t requested)
{
  if (!requested || !locked || inTransaction) return false;
  uc3bFrequency = requested; return true;
}
