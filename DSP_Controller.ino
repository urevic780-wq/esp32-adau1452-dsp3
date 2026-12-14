#include <Update.h>
#include "App_Core.h"

String dspBootStatus = "UNKNOWN";

void setupWebServer() {
  server.on("/", []() { server.send_P(200, "text/html", INDEX_HTML); });
  server.on("/api/vol", []() {
    masterVol = server.arg("v").toInt();
    isMuted = false;
    updateMasterVolume();
    triggerPopup("MASTER VOLUME", String(masterVol) + " dB", ST77XX_CYAN, map(masterVol, -60, 0, 0, 100));
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/sub", []() {
    subVol = server.arg("v").toFloat();
    updateSubVolume();
    triggerPopup("SUBWOOFER LEVEL", String(subVol, 1) + " dB", 0xFD20, map((int)subVol, -24, 12, 0, 100));
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/in", []() {
    currentInput = constrain(server.arg("i").toInt(), 0, 2);
    updateInput();
    const char* inNames[3] = {"ANALOG IN", "BLUETOOTH LDAC", "OPTICAL SPDIF"};
    triggerPopup("INPUT SOURCE", inNames[currentInput], ST77XX_CYAN);
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/xover", []() {
    if (server.hasArg("ss")) subSonicFreq = server.arg("ss").toFloat();
    if (server.hasArg("slp")) subLowPassFreq = server.arg("slp").toFloat();
    if (server.hasArg("sph")) subPhaseInv = (server.arg("sph").toInt() == 1);
    if (server.hasArg("ch")) {
      int c = constrain(server.arg("ch").toInt(), 0, 3);
      if (server.hasArg("hpf")) chHPF[c] = server.arg("hpf").toFloat();
      if (server.hasArg("lpf")) chLPF[c] = server.arg("lpf").toFloat();
      if (server.hasArg("ph")) chPhaseInv[c] = (server.arg("ph").toInt() == 1);
    }
    if (server.hasArg("mode")) {
      String m = server.arg("mode");
      if (m == "4ch") {
        for (int i = 0; i < 4; i++) {
          chHPF[i] = subLowPassFreq;
          chLPF[i] = 20000.0f;
          chPhaseInv[i] = false;
        }
        triggerPopup("SPEAKER MODE", "4CH FULL-RANGE", ST77XX_CYAN);
      } else if (m == "biamp") {
        chHPF[0] = subLowPassFreq; chLPF[0] = 2500.0f;  chPhaseInv[0] = false;
        chHPF[1] = 2500.0f;        chLPF[1] = 20000.0f; chPhaseInv[1] = false;
        chHPF[2] = subLowPassFreq; chLPF[2] = 2500.0f;  chPhaseInv[2] = false;
        chHPF[3] = 2500.0f;        chLPF[3] = 20000.0f; chPhaseInv[3] = false;
        triggerPopup("SPEAKER MODE", "2-WAY BI-AMP", 0xFD20);
      }
    } else {
      triggerPopup("CROSSOVER", "UPDATED OK", ST77XX_YELLOW);
    }
    updateCrossover();
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/eq", []() {
    int ch = server.arg("ch").toInt(), b = server.arg("b").toInt();
    int maxB = (ch == 0) ? 7 : 6;
    if (ch >= 0 && ch < 6 && b >= 0 && b < maxB) {
      eq[ch][b] = {server.arg("f").toFloat(), server.arg("g").toFloat(), server.arg("q").toFloat()};
      applyBiquad(ch, b);
      triggerPopup("PARAMETRIC EQ", "CH" + String(ch+1) + " B" + String(b+1), 0x07E0);
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/del", []() {
    int ch = server.arg("ch").toInt();
    if (ch >= 0 && ch < 5) {
      delays[ch] = server.arg("v").toInt();
      updateDelay(ch);
      triggerPopup("TIME DELAY", "CH" + String(ch+1) + ": " + String(delays[ch]), ST77XX_YELLOW);
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/cmd", []() {
    String c = server.arg("c");
    if (c == "mute") executeButtonAction(2);
    if (c == "power") executeButtonAction(0);
    float liveVol = DSP_ReadLevel(755);
    server.send(200, "text/plain", "BOOT=" + dspBootStatus + " | LIVE_VOL=" + String(liveVol, 4));
  });
  server.on("/api/btnmap", []() {
    int b = server.arg("b").toInt(), a = server.arg("a").toInt();
    if (b >= 0 && b < 10) {
      btnAction[b] = a;
      prefs.begin("dsp_cfg", false);
      prefs.putBytes("btn_map", btnAction, sizeof(btnAction));
      prefs.end();
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/api/preset", []() {
    if (server.hasArg("save")) {
      int p = server.arg("save").toInt();
      savePresetToFlash(p);
      triggerPopup("MEMORY SAVED", "PRESET P" + String(p + 1), ST77XX_GREEN);
      server.send(200, "text/plain", "SAVED");
    } else if (server.hasArg("load")) {
      loadPresetFromFlash(server.arg("load").toInt(), true);
      String json = "{\"ss\":" + String(subSonicFreq) + ",\"slp\":" + String(subLowPassFreq) + ",\"sph\":" + String(subPhaseInv?1:0) + ",";
      json += "\"hpf\":[" + String(chHPF[0]) + "," + String(chHPF[1]) + "," + String(chHPF[2]) + "," + String(chHPF[3]) + "],";
      json += "\"lpf\":[" + String(chLPF[0]) + "," + String(chLPF[1]) + "," + String(chLPF[2]) + "," + String(chLPF[3]) + "],";
      json += "\"cph\":[" + String(chPhaseInv[0]?1:0) + "," + String(chPhaseInv[1]?1:0) + "," + String(chPhaseInv[2]?1:0) + "," + String(chPhaseInv[3]?1:0) + "],";
      json += "\"eq\":[";
      for (int c = 0; c < 6; c++) {
        json += "[";
        for (int b = 0; b < 8; b++) {
          json += "{\"f\":" + String(eq[c][b].f) + ",\"g\":" + String(eq[c][b].g) + ",\"q\":" + String(eq[c][b].q) + "}";
          if (b < 7) json += ",";
        }
        json += "]";
        if (c < 5) json += ",";
      }
      json += "]}";
      server.send(200, "application/json", json);
    }
  });
  server.on("/api/ir", []() {
    if (server.hasArg("learn")) {
      learningIRIndex = server.arg("learn").toInt();
      triggerPopup("IR LEARN", "PRESS KEY ON REMOTE", ST77XX_YELLOW);
    }
    server.send(200, "text/plain", "LEARNING");
  });
  server.on("/update", HTTP_POST, []() {
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    delay(500);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      setPowerState(false);
      triggerPopup("FIRMWARE OTA", "UPDATING...", ST77XX_YELLOW);
      renderDisplay();
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) Update.printError(Serial);
      digitalWrite(PIN_LED, (millis() / 80) % 2);
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        triggerPopup("OTA SUCCESS!", "REBOOTING...", ST77XX_GREEN);
        renderDisplay();
      } else {
        Update.printError(Serial);
        triggerPopup("OTA ERROR!", "FAILED", ST77XX_RED);
      }
    }
  });
  server.begin();
}
void setup() {
  Serial.begin(115200);
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);
  for (int i = 0; i < 10; i++) pinMode(btnPins[i], INPUT_PULLUP);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(PIN_RELAY, LOW);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), isrEncoder, FALLING);

  tftSPI.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(76, 284);
  tft.setRotation(1);
  analogWrite(TFT_BL, 255);
  canvas.fillScreen(ST77XX_BLACK);
  canvas.setTextColor(ST77XX_CYAN);
  canvas.setTextSize(2);
  canvas.setCursor(45, 28);
  canvas.print("ADAU1452 DSP BOOT");
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 284, 76);

  DSP_InitSPI();
  default_download_IC_1();
  delay(100);

  DSP_WriteParam(755, floatTo8_24(0.1f));
  delay(10);
  float checkVal = DSP_ReadLevel(755);

  if (checkVal > 0.05f && checkVal < 0.15f) {
    dspBootStatus = "OK_ADAU1452_READY (" + String(checkVal, 4) + ")";
  } else {
    dspBootStatus = "ERROR_NO_DSP_REPLY (" + String(checkVal, 4) + ")";
  }

  prefs.begin("dsp_cfg", true);
  currentPreset = prefs.getInt("last_p", 0);
  if (prefs.getBytesLength("ir_codes") == sizeof(irCodes)) prefs.getBytes("ir_codes", irCodes, sizeof(irCodes));
  if (prefs.getBytesLength("btn_map") == sizeof(btnAction)) prefs.getBytes("btn_map", btnAction, sizeof(btnAction));
  prefs.end();

  loadPresetFromFlash(currentPreset, false);
  WiFi.softAP(AP_SSID, AP_PASS);
  setupWebServer();
  irrecv.enableIRIn();
  digitalWrite(PIN_RELAY, HIGH);
  triggerPopup("HI-FI DSP READY", "IP: 192.168.4.1", ST77XX_GREEN);
}

uint32_t lastFrameTime = 0, lastBtnTime = 0;

void loop() {
  server.handleClient();
  if (encDelta != 0 && systemPower) {
    masterVol = constrain(masterVol + encDelta, -60, 0);
    encDelta = 0;
    isMuted = false;
    updateMasterVolume();
    triggerPopup("MASTER VOLUME", String(masterVol) + " dB", ST77XX_CYAN, map(masterVol, -60, 0, 0, 100));
  }
  if (millis() - lastBtnTime > 250) {
    if (digitalRead(ENC_SW) == LOW && systemPower) {
      executeButtonAction(3);
      lastBtnTime = millis();
    }
    for (int i = 0; i < 10; i++) {
      if (digitalRead(btnPins[i]) == LOW) {
        executeButtonAction(btnAction[i]);
        lastBtnTime = millis();
        break;
      }
    }
  }
  if (irrecv.decode(&irResults)) {
    uint64_t code = irResults.value;
    if (code != 0xFFFFFFFFFFFFFFFFULL && code != 0) {
      if (learningIRIndex >= 0 && learningIRIndex < 14) {
        irCodes[learningIRIndex] = code;
        prefs.begin("dsp_cfg", false);
        prefs.putBytes("ir_codes", irCodes, sizeof(irCodes));
        prefs.end();
        learningIRIndex = -1;
        triggerPopup("IR REMOTE", "KEY SAVED OK!", ST77XX_GREEN);
      } else {
        if (code == irCodes[5]) setPowerState(!systemPower);
        else if (systemPower) {
          if (code == irCodes[0]) { masterVol = constrain(masterVol + 1, -60, 0); isMuted = false; updateMasterVolume(); triggerPopup("MASTER VOLUME", String(masterVol) + " dB", ST77XX_CYAN, map(masterVol, -60, 0, 0, 100)); }
          else if (code == irCodes[1]) { masterVol = constrain(masterVol - 1, -60, 0); isMuted = false; updateMasterVolume(); triggerPopup("MASTER VOLUME", String(masterVol) + " dB", ST77XX_CYAN, map(masterVol, -60, 0, 0, 100)); }
          else if (code == irCodes[2]) executeButtonAction(8);
          else if (code == irCodes[3]) executeButtonAction(9);
          else if (code == irCodes[4]) executeButtonAction(2);
          else if (code == irCodes[6]) executeButtonAction(1);
          else if (code == irCodes[7]) executeButtonAction(10);
          else if (code == irCodes[8]) executeButtonAction(11);
          else if (code == irCodes[9]) executeButtonAction(12);
          else if (code == irCodes[10]) executeButtonAction(4);
          else if (code == irCodes[11]) executeButtonAction(5);
          else if (code == irCodes[12]) executeButtonAction(6);
          else if (code == irCodes[13]) executeButtonAction(7);
        }
      }
    }
    irrecv.resume();
  }
  if (millis() - lastFrameTime > 33) {
    renderDisplay();
    lastFrameTime = millis();
  }
  updateStatusLED();
}
