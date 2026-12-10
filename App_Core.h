#ifndef APP_CORE_H
#define APP_CORE_H

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <math.h>
#include "SigmaStudioFW.h"
#include "dsp_IC_1.h"
#include "dsp_IC_1_PARAM.h"
#include "Web_UI.h"

const char* AP_SSID = "HiFi_DSP";
const char* AP_PASS = "12345678";

#define TFT_MOSI 40
#define TFT_SCLK 41
#define TFT_CS 42
#define TFT_DC 2
#define TFT_RST 1
#define TFT_BL 38

#define ENC_CLK 4
#define ENC_DT 5
#define ENC_SW 6

const uint8_t btnPins[10] = {7, 15, 16, 17, 21, 47, 48, 45, 39, 14};
uint8_t btnAction[10] = {0, 1, 2, 4, 5, 6, 7, 8, 9, 3};

#define PIN_RELAY 8
#define PIN_IR 18
#define PIN_LED 3

SPIClass tftSPI(HSPI);
Adafruit_ST7789 tft = Adafruit_ST7789(&tftSPI, TFT_CS, TFT_DC, TFT_RST);
GFXcanvas16 canvas(284, 76);

WebServer server(80);
Preferences prefs;
IRrecv irrecv(PIN_IR);
decode_results irResults;

bool systemPower = true;
bool isMuted = false;
int masterVol = -20;
float subVol = 0.0f;
int currentInput = 1;
int currentPreset = 0;
int delays[5] = {0, 0, 0, 0, 0};

struct EQBand { float f; float g; float q; };
EQBand eq[6][8];

float subSonicFreq = 25.0f;
float subLowPassFreq = 80.0f;
bool subPhaseInv = false;
float chHPF[4] = {80.0f, 2500.0f, 80.0f, 2500.0f};
float chLPF[4] = {2500.0f, 20000.0f, 2500.0f, 20000.0f};
bool chPhaseInv[4] = {false, false, false, false};

const uint16_t eqBaseAddr[6] = {361, 30422, 30462, 30502, 30542, 30582};
const uint16_t delayAddr[5] = {733, 688, 689, 690, 691};
const uint16_t rtaAddr[13] = {309, 310, 311, 312, 313, 314, 315, 316, 317, 318, 319, 320, 321};
float peakHold[13] = {0};

volatile int encDelta = 0;
uint32_t lastEncTime = 0;
int learningIRIndex = -1;
uint64_t irCodes[14] = {0};

uint32_t popupUntil = 0;
String popupTitle = "";
String popupValue = "";
uint16_t popupColor = ST77XX_CYAN;
int popupBarPct = -1;

void triggerPopup(String title, String val, uint16_t color, int barPct = -1) {
  popupTitle = title;
  popupValue = val;
  popupColor = color;
  popupBarPct = barPct;
  popupUntil = millis() + 3000;
}

void writeFilterBiquad(uint16_t addr, float f0, float Q, bool isHPF, bool bypass) {
  if (bypass) {
    DSP_SafeLoadBiquad(addr, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    return;
  }
  float Fs = 48000.0f;
  f0 = constrain(f0, 12.0f, 21000.0f);
  float w0 = 2.0f * PI * f0 / Fs;
  float alpha = sinf(w0) / (2.0f * Q);
  float cosw0 = cosf(w0);
  float b0, b1, b2;
  if (isHPF) {
    b0 = (1.0f + cosw0) / 2.0f;
    b1 = -(1.0f + cosw0);
    b2 = (1.0f + cosw0) / 2.0f;
  } else {
    b0 = (1.0f - cosw0) / 2.0f;
    b1 = 1.0f - cosw0;
    b2 = (1.0f - cosw0) / 2.0f;
  }
  float a0 = 1.0f + alpha;
  float a1 = -2.0f * cosw0;
  float a2 = 1.0f - alpha;
  b0 /= a0; b1 /= a0; b2 /= a0;
  a1 = -(a1 / a0); a2 = -(a2 / a0);
  DSP_SafeLoadBiquad(addr, b0, b1, b2, a1, a2);
}

void applyBiquad(int ch, int band) {
  if (ch > 0 && band >= 6) return;
  float Fs = 48000.0f;
  float f0 = constrain(eq[ch][band].f, 15.0f, 20000.0f);
  float dBgain = constrain(eq[ch][band].g, -24.0f, 15.0f);
  float Q = constrain(eq[ch][band].q, 0.3f, 20.0f);
  float A = powf(10.0f, dBgain / 40.0f);
  float w0 = 2.0f * PI * f0 / Fs;
  float alpha = sinf(w0) / (2.0f * Q);
  float cosw0 = cosf(w0);
  float b0 = 1.0f + alpha * A, b1 = -2.0f * cosw0, b2 = 1.0f - alpha * A;
  float a0 = 1.0f + alpha / A, a1 = -2.0f * cosw0, a2 = 1.0f - alpha / A;
  b0 /= a0; b1 /= a0; b2 /= a0;
  a1 = -(a1 / a0); a2 = -(a2 / a0);
  DSP_SafeLoadBiquad(eqBaseAddr[ch] + (band * 5), b0, b1, b2, a1, a2);
}

void bypassFixed2Way() {
  uint16_t biquads[8] = {502, 507, 30402, 30407, 512, 517, 30412, 30417};
  for (int i = 0; i < 8; i++) DSP_SafeLoadBiquad(biquads[i], 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
  DSP_WriteParam(867, 0);
  DSP_WriteParam(868, 0);
}

void updateCrossover() {
  bypassFixed2Way();
  writeFilterBiquad(eqBaseAddr[1] + 6 * 5, subSonicFreq, 0.7071f, true, subSonicFreq <= 15.5f);
  DSP_SafeLoadBiquad(eqBaseAddr[1] + 7 * 5, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);

  writeFilterBiquad(456, subLowPassFreq, 0.7071f, false, false);
  writeFilterBiquad(461, subLowPassFreq, 0.7071f, false, false);
  writeFilterBiquad(466, subLowPassFreq, 0.7071f, false, false);
  writeFilterBiquad(471, subLowPassFreq, 0.7071f, false, false);
  writeFilterBiquad(30366, subLowPassFreq, 0.7071f, true, false);
  writeFilterBiquad(30371, subLowPassFreq, 0.7071f, true, false);
  writeFilterBiquad(30376, subLowPassFreq, 0.7071f, true, false);
  writeFilterBiquad(30381, subLowPassFreq, 0.7071f, true, false);

  uint32_t subPol = subPhaseInv ? 0 : 1;
  DSP_WriteParam(859, subPol);
  DSP_WriteParam(860, subPol);

  for (int i = 0; i < 4; i++) {
    int eqCh = i + 2;
    writeFilterBiquad(eqBaseAddr[eqCh] + 6 * 5, chHPF[i], 0.7071f, true, chHPF[i] <= 21.0f);
    writeFilterBiquad(eqBaseAddr[eqCh] + 7 * 5, chLPF[i], 0.7071f, false, chLPF[i] >= 19900.0f);
  }
  DSP_WriteParam(819, chPhaseInv[1] ? 0 : 1);
  DSP_WriteParam(820, chPhaseInv[3] ? 0 : 1);
}
void updateMasterVolume() {
  float linear = (isMuted || !systemPower) ? 0.0f : powf(10.0f, (float)masterVol / 20.0f);
  DSP_WriteParam(755, floatTo8_24(linear));
}

void updateSubVolume() {
  DSP_WriteParam(735, floatTo8_24(powf(10.0f, subVol / 20.0f)));
}

void updateInput() {
  DSP_WriteParam(810, (uint32_t)currentInput);
}

void updateDelay(int ch) {
  DSP_WriteParam(delayAddr[ch], (uint32_t)constrain(delays[ch], 0, 1000));
}

void setPowerState(bool state) {
  systemPower = state;
  if (!systemPower) {
    updateMasterVolume();
    delay(120);
    digitalWrite(PIN_RELAY, LOW);
  } else {
    digitalWrite(PIN_RELAY, HIGH);
    delay(150);
    updateMasterVolume();
    triggerPopup("SYSTEM POWER", "ON / ACTIVE", ST77XX_GREEN);
  }
}

void applyAllSettings() {
  updateMasterVolume();
  updateSubVolume();
  updateInput();
  for (int i = 0; i < 5; i++) updateDelay(i);
  updateCrossover();
  for (int ch = 0; ch < 6; ch++) {
    int bands = (ch == 0) ? 7 : 6;
    for (int b = 0; b < bands; b++) applyBiquad(ch, b);
  }
}

void IRAM_ATTR isrEncoder() {
  uint32_t now = millis();
  if (now - lastEncTime < 3) return;
  if (digitalRead(ENC_DT) == HIGH) encDelta++;
  else encDelta--;
  lastEncTime = now;
}

void updateStatusLED() {
  uint32_t now = millis();
  if (learningIRIndex >= 0) {
    analogWrite(PIN_LED, ((now / 120) % 2) ? 255 : 0);
  } else if (!systemPower) {
    float breath = (exp(sin(now / 1100.0f * PI)) - 0.36787944f) * 108.0f;
    analogWrite(PIN_LED, constrain((int)breath, 2, 255));
  } else if (isMuted) {
    analogWrite(PIN_LED, ((now / 500) % 2) ? 255 : 0);
  } else {
    analogWrite(PIN_LED, 255);
  }
}

void renderDisplay() {
  canvas.fillScreen(ST77XX_BLACK);
  if (!systemPower) {
    analogWrite(TFT_BL, 15);
    canvas.setTextColor(0x7BEF);
    canvas.setTextSize(2);
    canvas.setCursor(98, 30);
    canvas.print("STANDBY");
    tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 284, 76);
    return;
  }
  analogWrite(TFT_BL, 255);
  if (millis() < popupUntil) {
    canvas.drawRoundRect(2, 2, 280, 72, 8, popupColor);
    canvas.setTextSize(1);
    canvas.setTextColor(0xAD55);
    canvas.setCursor(14, 10);
    canvas.print(popupTitle);
    canvas.setTextSize(3);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(14, 26);
    canvas.print(popupValue);
    if (popupBarPct >= 0) {
      int barW = map(constrain(popupBarPct, 0, 100), 0, 100, 0, 254);
      canvas.drawRect(14, 56, 256, 10, 0x4208);
      canvas.fillRect(15, 57, barW, 8, popupColor);
    } else {
      const char* inNames[3] = {"ANALOG", "BLUETOOTH", "OPTICAL"};
      canvas.setTextSize(1);
      canvas.setTextColor(ST77XX_YELLOW);
      canvas.setCursor(14, 58);
      canvas.printf("IN: %s | PRESET: P%d | VOL: %ddB", inNames[currentInput], currentPreset + 1, masterVol);
    }
    tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 284, 76);
    return;
  }
  const char* inShort[3] = {"ANALOG", "BT-LDAC", "OPTICAL"};
  canvas.setTextSize(1);
  canvas.setTextColor(0x07FF);
  canvas.setCursor(4, 2);
  canvas.print(inShort[currentInput]);
  canvas.setTextColor(0xFD20);
  canvas.setCursor(65, 2);
  canvas.printf("P%d", currentPreset + 1);
  canvas.setTextColor(0xAD55);
  canvas.setCursor(95, 2);
  canvas.printf("SUB:%+.0fdB", subVol);
  canvas.setCursor(220, 2);
  if (isMuted) {
    canvas.setTextColor(ST77XX_RED);
    canvas.print("MUTE");
  } else {
    canvas.setTextColor(ST77XX_WHITE);
    canvas.printf("VOL:%ddB", masterVol);
  }
  const char* freqLabels[13] = {"32", "63", "100", "160", "250", "400", "630", "1k", "1.6", "2.5", "4k", "8k", "16k"};
  for (int i = 0; i < 13; i++) {
    float lvl = DSP_ReadLevel(rtaAddr[i]);
    if (lvl < 0.0001f) lvl = 0.0001f;
    int h = map((int)constrain(20.0f * log10f(lvl), -55, 0), -55, 0, 2, 51);
    if (h > peakHold[i]) peakHold[i] = h;
    else if (peakHold[i] > 2) peakHold[i] -= 1.2f;
    int x = 6 + i * 21;
    for (int yOff = 0; yOff < h; yOff += 3) {
      uint16_t c = (yOff > 38) ? 0xF800 : ((yOff > 26) ? 0xFD20 : ((yOff < 10) ? 0x05FF : 0x07E0));
      canvas.fillRect(x, 66 - yOff - 2, 16, 2, c);
    }
    canvas.fillRect(x, 66 - (int)peakHold[i] - 2, 16, 2, ST77XX_WHITE);
    canvas.setTextSize(1);
    canvas.setTextColor(0x7BEF);
    canvas.setCursor(x, 68);
    canvas.print(freqLabels[i]);
  }
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 284, 76);
}

void savePresetToFlash(int p) {
  prefs.begin("dsp_cfg", false);
  String prefix = "p" + String(p) + "_";
  prefs.putFloat((prefix + "sub").c_str(), subVol);
  prefs.putFloat((prefix + "ss").c_str(), subSonicFreq);
  prefs.putFloat((prefix + "slp").c_str(), subLowPassFreq);
  prefs.putBool((prefix + "sph").c_str(), subPhaseInv);
  prefs.putBytes((prefix + "hpf").c_str(), chHPF, sizeof(chHPF));
  prefs.putBytes((prefix + "lpf").c_str(), chLPF, sizeof(chLPF));
  prefs.putBytes((prefix + "cph").c_str(), chPhaseInv, sizeof(chPhaseInv));
  prefs.putBytes((prefix + "del").c_str(), delays, sizeof(delays));
  prefs.putBytes((prefix + "eq").c_str(), eq, sizeof(eq));
  prefs.putInt("last_p", p);
  prefs.end();
}

void loadPresetFromFlash(int p, bool showPopup = true) {
  prefs.begin("dsp_cfg", true);
  String prefix = "p" + String(p) + "_";
  subVol = prefs.getFloat((prefix + "sub").c_str(), 0.0f);
  subSonicFreq = prefs.getFloat((prefix + "ss").c_str(), 25.0f);
  subLowPassFreq = prefs.getFloat((prefix + "slp").c_str(), 80.0f);
  subPhaseInv = prefs.getBool((prefix + "sph").c_str(), false);
  if (prefs.getBytesLength((prefix + "hpf").c_str()) == sizeof(chHPF)) prefs.getBytes((prefix + "hpf").c_str(), chHPF, sizeof(chHPF));
  if (prefs.getBytesLength((prefix + "lpf").c_str()) == sizeof(chLPF)) prefs.getBytes((prefix + "lpf").c_str(), chLPF, sizeof(chLPF));
  if (prefs.getBytesLength((prefix + "cph").c_str()) == sizeof(chPhaseInv)) prefs.getBytes((prefix + "cph").c_str(), chPhaseInv, sizeof(chPhaseInv));
  if (prefs.getBytesLength((prefix + "del").c_str()) == sizeof(delays)) prefs.getBytes((prefix + "del").c_str(), delays, sizeof(delays));
  if (prefs.getBytesLength((prefix + "eq").c_str()) == sizeof(eq)) prefs.getBytes((prefix + "eq").c_str(), eq, sizeof(eq));
  else {
    float defFreqs[8] = {40, 80, 160, 400, 1000, 3000, 7000, 14000};
    for (int c = 0; c < 6; c++)
      for (int b = 0; b < 8; b++)
        eq[c][b] = {defFreqs[b], 0.0f, 2.0f};
  }
  prefs.end();
  currentPreset = p;
  applyAllSettings();
  if (showPopup) {
    const char* pNames[4] = {"1: BASIC", "2: MOVIE / BASS", "3: NIGHT MODE", "4: DIRECT"};
    triggerPopup("ROOM EQ PRESET", pNames[p], ST77XX_YELLOW);
  }
}

void executeButtonAction(uint8_t act) {
  if (act == 0) { setPowerState(!systemPower); return; }
  if (!systemPower) return;
  const char* inNames[3] = {"ANALOG IN", "BLUETOOTH LDAC", "OPTICAL SPDIF"};
  switch (act) {
    case 1: currentInput = (currentInput + 1) % 3; updateInput(); triggerPopup("INPUT SOURCE", inNames[currentInput], ST77XX_CYAN); break;
    case 2: isMuted = !isMuted; updateMasterVolume(); triggerPopup("AUDIO MUTE", isMuted ? "MUTED" : "UNMUTED", isMuted ? ST77XX_RED : ST77XX_GREEN); break;
    case 3: loadPresetFromFlash((currentPreset + 1) % 4); break;
    case 4: loadPresetFromFlash(0); break;
    case 5: loadPresetFromFlash(1); break;
    case 6: loadPresetFromFlash(2); break;
    case 7: loadPresetFromFlash(3); break;
    case 8: subVol = constrain(subVol + 1.0f, -24.0f, 12.0f); updateSubVolume(); triggerPopup("SUBWOOFER LEVEL", String(subVol, 1) + " dB", 0xFD20, map((int)subVol, -24, 12, 0, 100)); break;
    case 9: subVol = constrain(subVol - 1.0f, -24.0f, 12.0f); updateSubVolume(); triggerPopup("SUBWOOFER LEVEL", String(subVol, 1) + " dB", 0xFD20, map((int)subVol, -24, 12, 0, 100)); break;
    case 10: currentInput = 0; updateInput(); triggerPopup("INPUT SOURCE", inNames[0], ST77XX_CYAN); break;
    case 11: currentInput = 1; updateInput(); triggerPopup("INPUT SOURCE", inNames[1], ST77XX_CYAN); break;
    case 12: currentInput = 2; updateInput(); triggerPopup("INPUT SOURCE", inNames[2], ST77XX_CYAN); break;
  }
}

#endif
