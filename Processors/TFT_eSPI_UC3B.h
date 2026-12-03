// UC3Bduino integration, MIT, UC3Bduino contributors.
#ifndef TFT_ESPI_UC3B_H
#define TFT_ESPI_UC3B_H
#define PROCESSOR_ID 0x3b0256
#define GENERIC_PROCESSOR
#define SUPPORT_TRANSACTIONS
#define SET_BUS_WRITE_MODE
#define SET_BUS_READ_MODE
#define DMA_BUSY_CHECK dmaWait()
#define SPI_BUSY_CHECK dmaWait()
#define INIT_TFT_DATA_BUS
#if TFT_MOSI != MOSI || TFT_SCLK != SCK || (TFT_MISO != MISO && TFT_MISO != -1)
#error "Select the hardware route in the UC3Bduino core, then use its MOSI/MISO/SCK names"
#endif
#define UC3B_TFT_PIN(P,V) do { dmaWait(); if (!spi.isDMABusy()) digitalWrite(P,V); } while (0)
#define DC_C UC3B_TFT_PIN(TFT_DC, LOW)
#define DC_D UC3B_TFT_PIN(TFT_DC, HIGH)
#define CS_L UC3B_TFT_PIN(TFT_CS, LOW)
#define CS_H UC3B_TFT_PIN(TFT_CS, HIGH)
#define T_CS_L
#define T_CS_H
#define TFT_RD -1
#define tft_Write_8(C) spi.transfer((uint8_t)(C))
#define tft_Write_16(C) spi.transfer16((uint16_t)(C))
#define tft_Write_16S(C) spi.transfer16((uint16_t)(((uint16_t)(C)>>8)|((uint16_t)(C)<<8)))
#define tft_Write_16N tft_Write_16
#define tft_Write_32(C) { tft_Write_16((C)>>16); tft_Write_16(C); }
#define tft_Write_32C(C,D) { tft_Write_16(C); tft_Write_16(D); }
#define tft_Write_32D(C) { tft_Write_16(C); tft_Write_16(C); }
#define tft_Read_8() spi.transfer((uint8_t)0)
#endif
