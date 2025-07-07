
#include "Arduino.h"

#define HW_ID "Arduino Nano Clone AIO"
#define REV_VERSION "v2.0"
#define SW_ID "IJD Relocker"

constexpr uint8_t CS_ADC = 2; // chip select / sync pin out channel for ADC
constexpr uint8_t ADC_RST = 7;

constexpr uint8_t CS_DAC = 8; // chip select / sync pin out channel for DAC
constexpr uint8_t LDAC = 9;   //
constexpr uint8_t DAC_ENABLE = 10;

constexpr float DAC_MAX_VOLTAGE = 2.0; // maximum output voltage of the DAC
constexpr float DAC_MIN_VOLTAGE = 0.0; // minimum output voltage of the DAC

constexpr float OUTPUT_MAX_VOLTAGE = 4.0;  // maximum output voltage of the opamps
constexpr float OUTPUT_MIN_VOLTAGE = -4.0; // minimum output voltage of the opamps

const SPISettings SPI_SETTINGS(
    50000000, MSBFIRST,
    SPI_MODE2); // settings to pass to SPI.beginTransaction

ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);

void setupChips()
{
    SPI.begin();                // setup SPI (set pins to in/out etc)
    digitalWrite(CS_ADC, HIGH); // CS pins need to start high
    digitalWrite(CS_DAC, HIGH);

    dac.init();
    dac.resetOutputs();
    adc.init();
}

DAC8564 getDAC()
{
    return dac;
}

float outputVoltsToDACVolts(float output_volts)
{
    if (output_volts < OUTPUT_MIN_VOLTAGE)
    {
        output_volts = OUTPUT_MIN_VOLTAGE;
    }
    else if (output_volts > OUTPUT_MAX_VOLTAGE)
    {
        output_volts = OUTPUT_MAX_VOLTAGE;
    }

    return (output_volts - OUTPUT_MIN_VOLTAGE) / (OUTPUT_MAX_VOLTAGE - OUTPUT_MIN_VOLTAGE) *
               (DAC_MAX_VOLTAGE - DAC_MIN_VOLTAGE) +
           DAC_MIN_VOLTAGE;
}

void setBufferedOutput(size_t channel, float voltage)
{
    if (channel > 1)
        return; // FIXME: Should return an error

    dac.setDACChannel(channel, outputVoltsToDACVolts(voltage));
}

float readInput(size_t channel)
{
    if (channel > 3)
        return 0.0; // FIXME: Should return an error

    adc.
}

// void setGlobalSettings(const ParameterLookup &params) {
//   settings.relockers_enabled[0] = atoi(params[1]);
//   settings.relockers_enabled[1] = atoi(params[2]);
//   settings.relockers_enabled[2] = atoi(params[3]);
//   settings.relockers_enabled[3] = atoi(params[4]);
//   settings.watcher_ch = atoi(params[5]);
//   // watcher.adc_ch = settings.watcher_ch;
//   OSFS::newFile(SETTINGS_FILE, settings, true);
// }

// void printGlobalSettings(const ParameterLookup &params) {
//   for (int i = 0; i < 4; i++) {
//     Serial.print(settings.relockers_enabled[i]);
//   }
//   Serial.print(settings.watcher_ch);
// }

void printRelockerSettings(const ParameterLookup &params)
{
    relockers[atoi(params[1])].printSettings();
}

void printAutoRelockStats(const ParameterLookup &params)
{
    relockers[atoi(params[1])].printAutoRelockStats();
}

void readCurrentADCChannel(const ParameterLookup &params)
{
    Serial.print(adc.setAndReadADC(atoi(params[1])), PRINT_DIGITS);
}

void readCurrentADCChannelMu(const ParameterLookup &params)
{
    Serial.print(adc.setAndReadADCMu(atoi(params[1])));
}

void setADCRange(const ParameterLookup &params)
{
    adc.setRange(atoi(params[1]));
    Serial.print(adc.range_low);
    Serial.print(',');
    Serial.print(adc.range_high);
}

void relock(const ParameterLookup &params)
{
    relockers[atoi(params[1])].relock();
}

void setUSBID(const ParameterLookup &params)
{
    strncpy(usb_id.vid, params[1], 5);
    strncpy(usb_id.pid, params[2], 5);
    strncpy(usb_id.ser, params[3], 10);
    OSFS::newFile("USBID", usb_id, true);
    ;
}

void getUSBID(const ParameterLookup &params)
{
    r = OSFS::getFile("USBID", usb_id);
    if (r != NOERR)
    {
        Serial.print("Error reading USB ID: ");
        Serial.print(int(r));
    }
    printUSBIdedntifier();
}

void setName(const ParameterLookup &params)
{
    strncpy(name, params[1], 10);
    OSFS::newFile("name", name, true);
}

void getName(const ParameterLookup &params)
{
    r = OSFS::getFile("name", name);
    if (r != NOERR)
    {
        Serial.print("Error getting name: ");
        Serial.print(int(r));
    }
    Serial.print(name);
}

void printUSBIdedntifier()
{
    Serial.print("USB VID:PID=");
    Serial.print(usb_id.vid);
    Serial.print(":");
    Serial.print(usb_id.pid);
    Serial.print(" SER=");
    Serial.print(usb_id.ser);
}

void identify(const ParameterLookup &) { printUSBIdedntifier(); }

void version(const ParameterLookup &) { Serial.print(F(REV_VERSION)); }

// Return the git version sstring
// Expects 0 params
void gitVersion(const ParameterLookup &) { Serial.print(F(LATEST_HASH)); }

void setAuto(const ParameterLookup &params)
{
    relockers[atoi(params[1])].settings.auto_relock = atoi(params[2]);
}

void printResult(const ParameterLookup &params)
{
    relockers[atoi(params[1])].printResult();
}

void printReadVoltages(const ParameterLookup &params)
{
    relockers[atoi(params[1])].printReadVoltages();
}

void register_commands()
{
    h.registerCommand(COMMANDHANDLER_HASH("RLCK"), 1,
                      relock); // ch
    h.registerCommand(COMMANDHANDLER_HASH("VOLT?"), 1, readCurrentADCChannel);
    h.registerCommand(COMMANDHANDLER_HASH("VOLT:BITS?"), 1,
                      readCurrentADCChannelMu);                // ch
    h.registerCommand(COMMANDHANDLER_HASH("VOLT"), 2, setDAC); // dac_ch, v
    h.registerCommand(COMMANDHANDLER_HASH("*RST:VOLT"), 0, resetOutputs);
    h.registerCommand(COMMANDHANDLER_HASH("SCAN"), 5,
                      sweep); // ch, min, max, step, freq
    h.registerCommand(COMMANDHANDLER_HASH("SETT:SCAN"), 4,
                      setScanSettings); // ch, min, max, steps
    h.registerCommand(
        COMMANDHANDLER_HASH("SETT:LOCK"), 7,
        setLockSettings); // ch, window_frac, min_diff, v_lock_threshold,
                          // v_rise_threshold, wait_time, auto_relock
    h.registerCommand(COMMANDHANDLER_HASH("SETT?"), 1,
                      printRelockerSettings);                        // ch
    h.registerCommand(COMMANDHANDLER_HASH("RSLT?"), 1, printResult); // ch
    h.registerCommand(COMMANDHANDLER_HASH("*RST"), 0, reset);
    // h.registerCommand(COMMANDHANDLER_HASH("SETT:GLOB"), 5,
    //                   setGlobalSettings);  // relockers_enabled, watcher_ch
    // h.registerCommand(COMMANDHANDLER_HASH("SETT:GLOB?"), 0,
    //                   printGlobalSettings);  // relockers_enabled, watcher_ch
    h.registerCommand(COMMANDHANDLER_HASH("*VER?"), 0, version);
    h.registerCommand(COMMANDHANDLER_HASH("*IDN"), 3,
                      setUSBID); // vid, pid, serial numbrt
    h.registerCommand(COMMANDHANDLER_HASH("*IDN?"), 0, getUSBID);
    h.registerCommand(COMMANDHANDLER_HASH("HASH?"), 0, gitVersion);
    h.registerCommand(COMMANDHANDLER_HASH("NAME"), 1, setName); // name
    h.registerCommand(COMMANDHANDLER_HASH("NAME?"), 0, getName);
    h.registerCommand(COMMANDHANDLER_HASH("AUTO"), 2, setAuto);
    h.registerCommand(COMMANDHANDLER_HASH("RSLT:VOLT?"), 1, printReadVoltages);
    h.registerCommand(COMMANDHANDLER_HASH("RNGE"), 1, setADCRange);
    h.registerCommand(COMMANDHANDLER_HASH("AUTO:STAT?"), 1, printAutoRelockStats);
}
