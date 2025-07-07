

// Initiate the hardware
void setupChips();

// Get a DAC8564 object for the DAC, to allow raw access to all DAC functions
DAC8564 getDAC();

// Convert desired output voltage to DAC votlage, accounting for output
// buffering op-amps
float outputVoltsToDACVolts(float output_volts);

// Set the op-amp output voltage on a specific channel
void setBufferedOutput(int channel, float voltage);

// Read a voltage from an input channel
float readInput(size_t channel);

void readADCMu(const ParameterLookup &params)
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
    h.registerCommand(COMMANDHANDLER_HASH("VOLT?"), 1, readADC);
    h.registerCommand(COMMANDHANDLER_HASH("VOLT:BITS?"), 1,
                      readADCMu);                              // ch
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
