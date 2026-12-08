#ifndef SIGMASTUDIOFW_H
#define SIGMASTUDIOFW_H

#include <Arduino.h>
#include <SPI.h>

typedef uint8_t ADI_REG_TYPE;

#define SIGMASTUDIOTYPE_FIXPOINT 0
#define SIGMASTUDIOTYPE_INTEGER  1
#define SIGMASTUDIOTYPE_8_24_CONVERT(x) ((int32_t)((x) * 16777216.0f))

#define DSP_MOSI  11
#define DSP_MISO  13
#define DSP_SCK   12
#define DSP_CS    10
#define DSP_RESET 9

SPIClass dspSPI(FSPI);

inline void DSP_InitSPI() {
  pinMode(DSP_CS, OUTPUT);
  digitalWrite(DSP_CS, HIGH);
  pinMode(DSP_RESET, OUTPUT);
  
  digitalWrite(DSP_RESET, LOW);
  delay(20);
  digitalWrite(DSP_RESET, HIGH);
  delay(50);

  dspSPI.begin(DSP_SCK, DSP_MISO, DSP_MOSI, DSP_CS);
  
  for (int i = 0; i < 3; i++) {
    digitalWrite(DSP_CS, LOW);
    delayMicroseconds(5);
    digitalWrite(DSP_CS, HIGH);
    delayMicroseconds(5);
  }
}

inline void SIGMA_WRITE_REGISTER_BLOCK(uint8_t devAddress, uint16_t address, uint16_t length, const ADI_REG_TYPE *pData) {
  dspSPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DSP_CS, LOW);
  dspSPI.transfer(0x00);
  dspSPI.transfer((address >> 8) & 0xFF);
  dspSPI.transfer(address & 0xFF);
  for (uint16_t i = 0; i < length; i++) {
    dspSPI.transfer(pData[i]);
  }
  digitalWrite(DSP_CS, HIGH);
  dspSPI.endTransaction();
}

inline void SIGMA_WRITE_DELAY(uint8_t devAddress, uint16_t length, const ADI_REG_TYPE *pData) {
  uint16_t ms = (pData[0] << 8) | pData[1];
  delay(ms > 0 ? ms : 10);
}

inline uint32_t floatTo8_24(float val) {
  int32_t fixed = (int32_t)(val * 16777216.0f);
  return (uint32_t)fixed;
}

inline void DSP_WriteParam(uint16_t addr, uint32_t val) {
  uint8_t buf[4];
  buf[0] = (val >> 24) & 0xFF;
  buf[1] = (val >> 16) & 0xFF;
  buf[2] = (val >> 8) & 0xFF;
  buf[3] = val & 0xFF;
  SIGMA_WRITE_REGISTER_BLOCK(0, addr, 4, buf);
}

inline void DSP_SafeLoadBiquad(uint16_t targetAddr, float b0, float b1, float b2, float a1, float a2) {
  DSP_WriteParam(124, floatTo8_24(b2));
  DSP_WriteParam(125, floatTo8_24(b1));
  DSP_WriteParam(126, floatTo8_24(b0));
  DSP_WriteParam(127, floatTo8_24(a2));
  DSP_WriteParam(128, floatTo8_24(a1));
  DSP_WriteParam(129, (uint32_t)targetAddr);
  delayMicroseconds(50);
}

inline float DSP_ReadLevel(uint16_t addr) {
  uint8_t buf[4] = {0};
  dspSPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
  digitalWrite(DSP_CS, LOW);
  dspSPI.transfer(0x01);
  dspSPI.transfer((addr >> 8) & 0xFF);
  dspSPI.transfer(addr & 0xFF);
  for (int i = 0; i < 4; i++) {
    buf[i] = dspSPI.transfer(0x00);
  }
  digitalWrite(DSP_CS, HIGH);
  dspSPI.endTransaction();
  int32_t raw = ((int32_t)buf[0] << 24) | ((int32_t)buf[1] << 16) | ((int32_t)buf[2] << 8) | buf[3];
  return (float)raw / 16777216.0f;
}

#endif
