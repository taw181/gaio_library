#include <arduino-timer.h>

#include "Arduino.h"
#include "CommandHandler.h"
#include "latest_hash.h"
#include "relocker.h"

#define HW_ID "Arduino Nano Clone Relocker Board"
#define REV_VERSION "v1.0"
#define SW_ID "IJD Relocker"

Timer<1, micros, uint32_t[2]> sweep_timer;

// Useful consts
const OSFS::result NOERR = OSFS::result::NO_ERROR;
const OSFS::result NOTFOUND = OSFS::result::FILE_NOT_FOUND;

uint16_t OSFS::startOfEEPROM = 1;
uint16_t OSFS::endOfEEPROM = 1024;

void OSFS::readNBytes(uint16_t address, unsigned int num, byte *output) {
  for (uint16_t i = address; i < address + num; i++) {
    *output = EEPROM.read(i);
    output++;
  }
}
void OSFS::writeNBytes(uint16_t address, unsigned int num, const byte *input) {
  for (uint16_t i = address; i < address + num; i++) {
    EEPROM.update(i, *input);
    input++;
  }
}

const uint8_t CS_ADC = 2;  // chip select / sync pin out channel for ADC
const uint8_t ADC_RST = 7;

const uint8_t CS_DAC = 8;  // chip select / sync pin out channel for DAC
const uint8_t LDAC = 9;    //
const uint8_t DAC_ENABLE = 10;

const SPISettings SPI_SETTINGS(
    50000000, MSBFIRST,
    SPI_MODE2);  // settings to pass to SPI.beginTransaction

struct GlobalSettings {
  bool relockers_enabled[4];
  float watcher_ch;
};

GlobalSettings settings;

const GlobalSettings DEFAULT_SETTINGS = {{true, false, false, false}, 5};

const char *SETTINGS_FILE = "global settings";

struct USB_ID {
  uint16_t vid = 0;  // = 'USB VID:PID=XXXX:XXXX SER=AAXXXXX';
  uint16_t pid = 0;
  char ser[10] = "AAXXXXX";
};

USB_ID usb_id;

int x;

char name[10] = "unnamed";

ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);

Relocker relockers[4] = {Relocker(0, 0, dac, adc), Relocker(1, 1, dac, adc),
                         Relocker(2, 2, dac, adc), Relocker(3, 3, dac, adc)};

Watcher watcher = Watcher(4, adc);

OSFS::result r;

CommandHandler<22> h;

commandFunction relock;
commandFunction setDAC;
commandFunction readADC;
commandFunction resetOutputs;
commandFunction sweep;
commandFunction setScanSettings;
commandFunction setLockSettings;
commandFunction printRelockerSettings;
commandFunction printResult;
commandFunction reset;
commandFunction setGlobalSettings;
commandFunction printGlobalSettings;
commandFunction getUSBID;
commandFunction setUSBID;
commandFunction identify;
commandFunction version;
commandFunction gitVersion;
commandFunction setName;
commandFunction getName;
commandFunction setAuto;
commandFunction printReadVoltages;

void setup() {
  Serial.begin(57600);
  setupChips();
  register_commands();

  r = OSFS::getFile(SETTINGS_FILE, settings);
  if (r == NOTFOUND) {
    settings = DEFAULT_SETTINGS;
    OSFS::newFile(SETTINGS_FILE, settings, true);
  }
  if (r != NOERR) {
    Serial.print("getting global settings error: ");
    Serial.println(int(r));
  }
  watcher.adc_ch = settings.watcher_ch;

  for (uint8_t i = 0; i < 4; i++) {
    relockers[i].init();  // load settings from memory
  }
};

void loop() {
  // put your main code here, to run repeatedly:

  // Check for commands
  if (h.commandWaiting()) {
    // Execute first waiting command
    CommandHandlerReturn result = h.executeCommand();

    // Report any errors
    switch (result) {
      case CommandHandlerReturn::COMMAND_NOT_FOUND:

        Serial.println(F("Command not found"));
        break;

      case CommandHandlerReturn::WRONG_NUM_OF_PARAMS:

        Serial.println(F("Wrong number of params"));
        break;

      default:
        if (int(result) == 0) {
          Serial.println(F("Command completed"));
        } else {
          Serial.print(F("Error code "));
          Serial.println(int(result));
        }
    }
  }

  for (uint8_t i = 0; i < 4; i++) {
    if (settings.relockers_enabled[i]) {
      relockers[i].run();
    }
  }

  if (settings.watcher_ch < 4 && watcher.check()) {
    for (uint8_t i = 0; i < 4; i++) {
      if (settings.relockers_enabled[i]) {
        relockers[i].relock();
        delayMicroseconds(relockers[i].settings.wait_time);
      }
    }
  }

  // Check for serial input
  while (Serial.available()) {
    // Queue input for processing
    h.addCommandChar(Serial.read());
  }
}

void setupChips() {
  SPI.begin();                 // setup SPI (set pins to in/out etc)
  digitalWrite(CS_ADC, HIGH);  // CS pins need to start high
  digitalWrite(CS_DAC, HIGH);

  dac.init();
  dac.resetOutputs();
  adc.init();
  adc.setChannelRange(0, 0);
  // adc.setChannelRange(1, 1);
  // adc.setChannelRange(2, 1);
  // Serial.print(adc.muToVolts(65000));
}

void resetOutputs(const ParameterLookup &params) { dac.resetOutputs(); }

void (*resetFunc)(void) = 0;  // create a standard reset function
void reset(const ParameterLookup &params) { resetFunc(); }

int readSerial() {
  if (Serial.available() > 0) {
    return Serial.parseInt();
  } else {
    return 0;
  }
}

void setScanSettings(const ParameterLookup &params) {
  Relocker &r = relockers[atoi(params[1])];
  r.settings.v_min = atof(params[2]);
  r.settings.v_max = atof(params[3]);
  r.settings.n_steps = atoi(params[4]);

  r.updateSettings();
}

void setLockSettings(const ParameterLookup &params) {
  Relocker &r = relockers[atoi(params[1])];
  r.settings.window_frac = atof(params[2]);
  r.settings.min_diff = atof(params[3]);
  r.settings.v_low_threshold = atof(params[4]);
  r.settings.v_rise_threshold = atof(params[5]);
  r.settings.wait_time = atol(params[6]);
  r.settings.auto_relock = atoi(params[7]);

  r.updateSettings();
}

void clearSettings(const ParameterLookup &params) {
  relockers[atoi(params[1])].clearSettings();
}

void setDAC(const ParameterLookup &params) {
  // set dac channel (param 1) to voltage (param 2)
  dac.setDACChannel(atoi(params[1]), atof(params[2]));
}

void sweep(const ParameterLookup &params) {
  int8_t t_min = 20;  // microseconds
  uint8_t dac_ch = atoi(params[1]);
  float v_min = atof(params[2]);
  float v_max = atof(params[3]);
  float v_step = atof(params[4]);
  float freq = atof(params[5]);
  // Serial.println("setting up");
  uint32_t n_steps = uint32_t((v_max - v_min) / v_step);
  uint16_t v_min_mu = dac.voltsToMu(v_min);
  uint16_t v_max_mu = dac.voltsToMu(v_max);
  uint32_t v_step_mu = dac.voltsToMu(v_step) - dac.voltsToMu(0);
  Serial.print("v_max_mu: ");
  Serial.println(v_max_mu);
  Serial.print("v_step_mu: ");
  Serial.println(v_step_mu);
  // uint32_t n_steps = uint32_t(1000000 * 0.5 / freq) / t_min;
  // uint32_t v_step_mu = (v_max_mu - v_min_mu) / n_steps;
  Serial.println();
  Serial.print("steps: ");
  Serial.println(n_steps);
  int32_t delay_0 = int32_t((1000000 / (freq * n_steps * 2)) - t_min);
  // Serial.println("delay0");
  int32_t delay = (delay_0 > 0) ? delay_0 : 0;
  // uint16_t delay = 0;
  Serial.print("delay: ");
  Serial.println(delay);
  bool sweeping = true;
  // Serial.println("sweeping");
  while (sweeping) {
    for (uint32_t v_act = v_min_mu; v_act <= v_max_mu; v_act += v_step_mu) {
      // Serial.println(i);
      dac.setDACChannelMu(dac_ch, v_act);
      // v_act += v_step_mu;
      delayMicroseconds(delay);
    };
    // Serial.println("up done");
    for (uint32_t v_act = v_max_mu; v_act >= v_min_mu; v_act -= v_step_mu) {
      dac.setDACChannelMu(dac_ch, v_act);
      // v_act -= v_step_mu;
      delayMicroseconds(delay);
    };
    // Serial.println("down done");
    if (readSerial() == 1) {  // user can stop the sweeping by sending a 1.
      // only checks every 10 ramps
      sweeping = false;
      dac.setDACChannel(dac_ch, 0.0);
      Serial.println("Finished sweeping");
      return;
    }
  }
}

void setGlobalSettings(const ParameterLookup &params) {
  settings.relockers_enabled[0] = atoi(params[1]);
  settings.relockers_enabled[1] = atoi(params[2]);
  settings.relockers_enabled[2] = atoi(params[3]);
  settings.relockers_enabled[3] = atoi(params[4]);
  settings.watcher_ch = atoi(params[5]);
  watcher.adc_ch = settings.watcher_ch;
  OSFS::newFile(SETTINGS_FILE, settings, true);
}

void printGlobalSettings(const ParameterLookup &params) {
  Serial.print("relockers enabled: ");
  for (int i = 0; i < 4; i++) {
    Serial.print(settings.relockers_enabled[i]);
    Serial.println(" ");
  }
  Serial.print("watcher ch: ");
  Serial.println(settings.watcher_ch);
}

void printRelockerSettings(const ParameterLookup &params) {
  relockers[atoi(params[1])].printSettings();
}

void calibrate(const ParameterLookup &params) {
  relockers[atoi(params[1])].calibrate();
}

void readADC(const ParameterLookup &params) {
  adc.setADCChannel(atoi(params[1]));
  adc.readAndPrint(atoi(params[1]));
}

void relock(const ParameterLookup &params) {
  relockers[atoi(params[1])].relock();
}

void setUSBID(const ParameterLookup &params) {
  usb_id.vid = atoi(params[1]);
  usb_id.pid = atoi(params[2]);
  strncpy(usb_id.ser, params[3], 10);
  OSFS::newFile("USBID", usb_id, true);
  ;
}

void getUSBID(const ParameterLookup &params) {
  r = OSFS::getFile("USBID", usb_id);
  if (r != NOERR) {
    Serial.print("Error reading USB ID: ");
    Serial.println(int(r));
  }
  printUSBIdedntifier();
}

void setName(const ParameterLookup &params) {
  strncpy(name, params[1], 10);
  OSFS::newFile("name", name, true);
}

void getName(const ParameterLookup &params) {
  r = OSFS::getFile("name", name);
  if (r != NOERR) {
    Serial.print("Error getting name: ");
    Serial.println(int(r));
  }
  Serial.println(name);
}

String printUSBIdedntifier() {
  Serial.print("USB VID:PID=");
  Serial.print(usb_id.vid);
  Serial.print(":");
  Serial.print(usb_id.pid);
  Serial.print(" SER=");
  Serial.println(usb_id.ser);
}

void identify(const ParameterLookup &) {
  getUSBID(0);
  Serial.print("Hello! My name is ");
  getName(0);
  Serial.print("I'm a ");
  Serial.print(HW_ID);
  Serial.print(", revision ");
  Serial.println(REV_VERSION);
  Serial.print("I've been flashed as a ");
  Serial.print(SW_ID);
  Serial.print(", git hash ");
  Serial.println(LATEST_HASH);
}

// Return the version string
// Expects 0 params
void version(const ParameterLookup &) {
  Serial.print("Hardware revision: ");
  Serial.println(F(REV_VERSION));
}

// Return the git version sstring
// Expects 0 params
void gitVersion(const ParameterLookup &) { Serial.println(F(LATEST_HASH)); }

void setAuto(const ParameterLookup &params) {
  relockers[atoi(params[1])].settings.auto_relock = atoi(params[2]);
}

void printResult(const ParameterLookup &params) {
  relockers[atoi(params[1])].printResult();
}

void printReadVoltages(const ParameterLookup &params) {
  relockers[atoi(params[1])].printReadVoltages();
}

void register_commands() {
  h.registerCommand(COMMANDHANDLER_HASH("RLCK"), 1,
                    relock);  // ch
  h.registerCommand(COMMANDHANDLER_HASH("VOLT?"), 1,
                    readADC);                                 // ch
  h.registerCommand(COMMANDHANDLER_HASH("VOLT"), 2, setDAC);  // dac_ch, v
  h.registerCommand(COMMANDHANDLER_HASH("*RST:VOLT"), 0, resetOutputs);
  h.registerCommand(COMMANDHANDLER_HASH("SCAN"), 5,
                    sweep);  // ch, min, max, step, freq
  h.registerCommand(COMMANDHANDLER_HASH("SETT:SCAN"), 4,
                    setScanSettings);  // ch, min, max, steps
  h.registerCommand(
      COMMANDHANDLER_HASH("SETT:LOCK"), 7,
      setLockSettings);  // ch, window_frac, min_diff, v_lock_threshold,
                         // v_rise_threshold, wait_time, auto_relock
  h.registerCommand(COMMANDHANDLER_HASH("SETT?"), 1,
                    printRelockerSettings);                         // ch
  h.registerCommand(COMMANDHANDLER_HASH("RSLT?"), 1, printResult);  // ch
  h.registerCommand(COMMANDHANDLER_HASH("*RST"), 0, reset);
  h.registerCommand(COMMANDHANDLER_HASH("SETT:GLOB"), 5,
                    setGlobalSettings);  // relockers_enabled, watcher_ch
  h.registerCommand(COMMANDHANDLER_HASH("SETT:GLOB?"), 0,
                    printGlobalSettings);  // relockers_enabled, watcher_ch
  h.registerCommand(COMMANDHANDLER_HASH("*USB?"), 0, getUSBID);
  h.registerCommand(COMMANDHANDLER_HASH("*USB"), 3,
                    setUSBID);  // vid, pid, serial numbrt
  h.registerCommand(COMMANDHANDLER_HASH("*VER?"), 0, version);
  h.registerCommand(COMMANDHANDLER_HASH("*IDN?"), 0, identify);
  h.registerCommand(COMMANDHANDLER_HASH("HASH?"), 0, gitVersion);
  h.registerCommand(COMMANDHANDLER_HASH("NAME"), 1, setName);  // name
  h.registerCommand(COMMANDHANDLER_HASH("NAME?"), 0, getName);
  h.registerCommand(COMMANDHANDLER_HASH("AUTO"), 2, setAuto);
  h.registerCommand(COMMANDHANDLER_HASH("RSLT?:VOLT"), 1, printReadVoltages);
}
