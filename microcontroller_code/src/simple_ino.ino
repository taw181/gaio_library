#include <OSFS.h>  // File system for EEPROM by C Baynham
#include <SPI.h>   // SPI library

#include "Arduino.h"
#include "CommandHandler.h"  // Handler for serial commands by C Baynham
#include "latest_hash.h"     // For git versioning
#include "simple_io.h"       // example class for setting stuff on the board

#define HW_ID "Arduino Nano Clone AIO Board"
#define REV_VERSION "v1.0"
#define SW_ID "Simple Demo"

// This section defines stuff for talking to the EEPROM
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
OSFS::result r;

struct GainSettings{
  float p_gain = 1.0;
  float i_gain = 2.0;
  float d_gain = 3.0;

};

// SPI settings
const SPISettings SPI_SETTINGS(
    50000000, MSBFIRST,
    SPI_MODE2);  // settings to pass to SPI.beginTransaction

// for naming the board
struct USB_ID {
  char vid[5] = "XXXX";  // = 'USB VID:PID=XXXX:XXXX SER=AAXXXXX';
  char pid[5] = "XXXX";
  char ser[10] = "AAAAAAA";
};
USB_ID usb_id;

char name[10] = "unnamed";

// This section defines the pins for the ADC and DAC
const uint8_t CS_ADC = 2;  // chip select / sync pin out channel for ADC
const uint8_t ADC_RST = 7;

const uint8_t CS_DAC = 8;  // chip select / sync pin out channel for DAC
const uint8_t LDAC = 9;    //
const uint8_t DAC_ENABLE = 10;

// This section defines the ADC and DAC class instances used by the Setter
// instances
ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);

// create four "setter" objects, one for each channel of dac and adc
Setter setters[4] = {Setter(0, 0, dac, adc), Setter(1, 1, dac, adc),
                     Setter(2, 2, dac, adc), Setter(3, 3, dac, adc)};

// create a command Handler called h to read the serial input
CommandHandler<15>  // buffer size for 15 commands
    h;
// define the functions that will be called by the command handler
commandFunction write;
commandFunction read;
commandFunction writeAndStore;
commandFunction readAndStore;
commandFunction getStoredValues;
commandFunction getUSBID;
commandFunction setUSBID;
commandFunction version;
commandFunction gitVersion;
commandFunction setName;
commandFunction getName;

void setup() {
  Serial.begin(57600);
  setupChips();
  register_commands();

  // char file_name[5] = "gain";
  // GainSettings gain_settings;
  // r = OSFS::getFile(file_name, gain_settings);
  // if (r == OSFS::result::UNFORMATTED) {
  //   OSFS::format();
  // };
  // if (r == OSFS::result::FILE_NOT_FOUND) {
  //   OSFS::newFile(file_name, gain_settings, true);
  // } else {
  //   OSFS::getFile(file_name, gain_settings);
  // };
};

// void loop() {
//   // put your main code here, to run repeatedly:

//   // Check for commands
//   if (h.commandWaiting()) {
//     // Execute first waiting command
//     CommandHandlerReturn result = h.executeCommand();
//     Serial.print(',');
//     // Report any errors
//     switch (result) {
//       case CommandHandlerReturn::COMMAND_NOT_FOUND:
//         Serial.println(F("Command not found"));
//         break;

//       case CommandHandlerReturn::WRONG_NUM_OF_PARAMS:

//         Serial.println(F("Wrong number of params"));
//         break;

//       default:
//         // Serial.println(F("Command completed"));
//         Serial.print(F("Error code "));
//         Serial.println(int(result));
//     }
//   }
//   // Check for serial input
//   while (Serial.available()) {
//     // Queue input for processing
//     h.addCommandChar(Serial.read());
//   }
// }

void loop() {
  float v_read = 0.0;
  float v_write = 0.0;
  Setter setter = setters[0];
  float gain = setter.settings.gain;
  adc.setADCChannel(0);
  while (true) {
    v_read = adc.readADC();
    v_write = v_read * gain;
    dac.setDACChannel(0, v_write);
    delay(100);
  }
  

}

void setupChips() {
  SPI.begin();                 // setup SPI (set pins to in/out etc)
  digitalWrite(CS_ADC, HIGH);  // CS pins need to start high
  digitalWrite(CS_DAC, HIGH);

  dac.init();
  dac.resetOutputs();
  adc.init();
  // adc.setRange(1);
}

// the following functions are called by the command handler
void write(const ParameterLookup &params)
// set dac channel (param 1) to voltage (param 2)
{
  setters[atoi(params[1])].setDAC(atof(params[2]));
}

void writeAndStore(const ParameterLookup &params) {
  setters[atoi(params[1])].setAndStoreDAC(atof(params[2]));
}

void read(const ParameterLookup &params) { setters[atoi(params[1])].readADC(); }

void readAndStore(const ParameterLookup &params) {
  setters[atoi(params[1])].readAndStoreADC();
}

void getStoredValues(const ParameterLookup &params) {
  Setter setter = setters[atoi(params[1])];
  OSFS::getFile(setter.file_name, setter.settings);
  setter.printSettings();
}

void setUSBID(const ParameterLookup &params) {
  strncpy(usb_id.vid, params[1], 5);
  strncpy(usb_id.pid, params[2], 5);
  strncpy(usb_id.ser, params[3], 10);
  OSFS::newFile("USBID", usb_id, true);
  ;
}

void getUSBID(const ParameterLookup &params) {
  r = OSFS::getFile("USBID", usb_id);
  if (r != NOERR) {
    Serial.print("Error reading USB ID: ");
    Serial.print(int(r));
  }
  printUSBIdedntifier();
}

void printUSBIdedntifier() {
  Serial.print("USB VID:PID=");
  Serial.print(usb_id.vid);
  Serial.print(":");
  Serial.print(usb_id.pid);
  Serial.print(" SER=");
  Serial.print(usb_id.ser);
}

void setName(const ParameterLookup &params) {
  strncpy(name, params[1], 10);
  OSFS::newFile("name", name, true);
}

void getName(const ParameterLookup &params) {
  r = OSFS::getFile("name", name);
  if (r != NOERR) {
    Serial.print("Error getting name: ");
    Serial.print(int(r));
  }
  Serial.print(name);
}

void identify(const ParameterLookup &) { printUSBIdedntifier(); }

void version(const ParameterLookup &) { Serial.print(F(REV_VERSION)); }

// Return the git version sstring
// Expects 0 params
void gitVersion(const ParameterLookup &) { Serial.print(F(LATEST_HASH)); }

// register the commands with the command handler, giving them names to enter in
// the serial interface
void register_commands() {
  h.registerCommand(COMMANDHANDLER_HASH("WRITE"), 2, write);  // ch, v
  h.registerCommand(COMMANDHANDLER_HASH("READ"), 1, read);    // ch
  h.registerCommand(COMMANDHANDLER_HASH("WRITE:STORE"), 2,
                    writeAndStore);  // ch, v
  h.registerCommand(COMMANDHANDLER_HASH("READ:STORE"), 1, readAndStore);  // ch
  h.registerCommand(COMMANDHANDLER_HASH("*VER?"), 0, version);
  h.registerCommand(COMMANDHANDLER_HASH("*IDN"), 3,
                    setUSBID);  // vid, pid, serial numbrt
  h.registerCommand(COMMANDHANDLER_HASH("*IDN?"), 0, getUSBID);
  h.registerCommand(COMMANDHANDLER_HASH("HASH?"), 0, gitVersion);
  h.registerCommand(COMMANDHANDLER_HASH("NAME"), 1, setName);  // name
  h.registerCommand(COMMANDHANDLER_HASH("NAME?"), 0, getName);
  h.registerCommand(COMMANDHANDLER_HASH("STORE?"), 1, getStoredValues);  // ch
}
