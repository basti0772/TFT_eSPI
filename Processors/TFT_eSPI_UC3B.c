// UC3Bduino integration, MIT, UC3Bduino contributors.
SPIClass &spi = SPI;
// One hardware bus, one foreground DMA owner. No heap or framebuffer.
static uint8_t uc3bTxPixels[1024];
void TFT_eSPI::pushBlock(uint16_t color, uint32_t len)
{
  if (DMA_Enabled && len) {
    dmaWait();
    if (dmaBusy() || lastDMAError()) return;
    for (unsigned int i=0; i<sizeof(uc3bTxPixels); i+=2) {
      uc3bTxPixels[i]=(uint8_t)(color>>8); uc3bTxPixels[i+1]=(uint8_t)color;
    }
    while (len) {
      uint32_t chunk=len>512?512:len;
      dmaWait();
      if (dmaBusy() || lastDMAError() || !spi.transferDMA(uc3bTxPixels,chunk*2)) return;
      len-=chunk;
    }
    return;
  }
  while (len-- && spi) { spi.transfer16(color); }
}
void TFT_eSPI::pushPixels(const void *data, uint32_t len)
{
  dmaWait();
  if (dmaBusy() || lastDMAError()) return;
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

bool TFT_eSPI::initDMA(bool ctrl_cs)
{
  if (ctrl_cs) return false; // Software CS only, as on other non-ESP ports.
  if (DMA_Enabled) return true;
  uc3bDMAError=0;
  return DMA_Enabled=spi.beginDMA();
}
bool TFT_eSPI::dmaBusy(void) {
  bool busy=spi.isDMABusy();
  if (DMA_Enabled && spi.lastError()) uc3bDMAError=spi.lastError();
  return busy;
}
void TFT_eSPI::dmaWait(void)
{
  if (spi.isDMABusy() && !spi.waitDMA(1000)) uc3bDMAError=spi.lastError();
  if (DMA_Enabled && spi.lastError()) uc3bDMAError=spi.lastError();
}
void TFT_eSPI::deInitDMA(void)
{
  dmaWait(); spi.endDMA();
  if (!spi.isDMABusy()) DMA_Enabled=false;
}
uint8_t TFT_eSPI::lastDMAError(void) { return uc3bDMAError?uc3bDMAError:spi.lastError(); }

void TFT_eSPI::pushPixelsDMA(uint16_t *image, uint32_t len)
{
  if (!DMA_Enabled || !len) return;
  dmaWait();
  if (dmaBusy() || lastDMAError()) return;
  if (len>0x7fffffffUL || !SPI.dmaBufferValid(image,(size_t)len*2)) {
    uc3bDMAError=UC3B_SPI_ARGUMENT; return;
  }
  const uint8_t *source=(const uint8_t*)image;
  while (len) {
    uint32_t chunk=len>512?512:len;
    dmaWait();
    if (dmaBusy() || lastDMAError()) return;
    for (uint32_t i=0;i<chunk;++i) {
      uint16_t color; memcpy(&color,source,2); source+=2;
      if (!_swapBytes) color=(uint16_t)((color>>8)|(color<<8));
      uc3bTxPixels[2*i]=(uint8_t)(color>>8); uc3bTxPixels[2*i+1]=(uint8_t)color;
    }
    if (!spi.transferDMA(uc3bTxPixels,chunk*2)) return;
    len-=chunk;
  }
}

void TFT_eSPI::pushImageDMA(int32_t x,int32_t y,int32_t w,int32_t h,uint16_t *data,uint16_t *buffer)
{
  if (!DMA_Enabled || _vpOoB || w<1 || h<1) return;
  uint64_t pixels=(uint64_t)(uint32_t)w*(uint32_t)h;
  if (pixels>0x7fffffffUL || !SPI.dmaBufferValid(data,(size_t)pixels*2)) {
    uc3bDMAError=UC3B_SPI_ARGUMENT; return;
  }
  // Wide arithmetic prevents signed coordinate overflow when clipping.
  int64_t left=(int64_t)x+_xDatum, top=(int64_t)y+_yDatum;
  int64_t right=left+w, bottom=top+h;
  if (left>=_vpW || top>=_vpH || right<=_vpX || bottom<=_vpY) return;
  int32_t dx=left<_vpX?(int32_t)(_vpX-left):0;
  int32_t dy=top<_vpY?(int32_t)(_vpY-top):0;
  int32_t dw=(int32_t)((right>_vpW?_vpW:right)-(left<_vpX?_vpX:left));
  int32_t dh=(int32_t)((bottom>_vpH?_vpH:bottom)-(top<_vpY?_vpY:top));
  dmaWait(); if (dmaBusy() || lastDMAError()) return;
  if (buffer) {
    uintptr_t a=(uintptr_t)data, b=(uintptr_t)buffer;
    size_t bytes=(size_t)dw*dh*2;
    // Caller-provided destination must be SRAM and large enough for clipped pixels.
    if (b<4 || b>=0x8000UL || bytes>0x8000UL-b ||
        (b!=a && b<a+(size_t)pixels*2 && a<b+bytes)) {
      uc3bDMAError=UC3B_SPI_ARGUMENT; return;
    }
    for (int32_t row=0;row<dh;++row)
      memmove(buffer+(size_t)row*dw,data+(size_t)(row+dy)*w+dx,(size_t)dw*2);
    data=buffer; w=dw; dx=dy=0;
  }
  setAddrWindow((int32_t)(left< _vpX?_vpX:left),
                (int32_t)(top < _vpY?_vpY:top),dw,dh);
  if (dw==w && !dx) pushPixelsDMA(data+(size_t)dy*w,(uint32_t)dw*dh);
  else for (int32_t row=0;row<dh;++row) {
    pushPixelsDMA(data+(size_t)(row+dy)*w+dx,(uint32_t)dw);
    if (lastDMAError()) break;
  }
}
