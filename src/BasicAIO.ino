#include <CommandHandler.h>

#include "GeneralAIO.h"
#include "latest_hash.h"

const size_t NUM_CHANNELS = 4;
const unsigned int PRINT_DIGITS = 6;

CommandHandler<25> h;

commandFunction setDAC;
commandFunction readADC;
commandFunction reset;
commandFunction gitVersion;
commandFunction identity;

// Forward defs
void register_commands();
void doSerialCommands();

void setup()
{
  Serial.begin(115200);
  setupChips();
  register_commands();
  getDAC().resetOutputs();
};

void loop()
{
  doSerialCommands();
}

/**
 * @brief Check for / process serial input. Run any commands that the user
 * requests.
 */
void doSerialCommands()
{
  // Check for commands
  if (h.commandWaiting())
  {
    // Execute first waiting command
    CommandHandlerReturn result = h.executeCommand();

    // Report any errors
    switch (result)
    {
    case CommandHandlerReturn::NO_ERROR:
      break;

    case CommandHandlerReturn::COMMAND_NOT_FOUND:
      Serial.print(F("Command not found"));
      break;

    case CommandHandlerReturn::WRONG_NUM_OF_PARAMS:
      Serial.print(F("Wrong number of params"));
      break;
    }
    if (result != CommandHandlerReturn::NO_ERROR)
    {
      Serial.print(F(" - Error code "));
      Serial.println(int(result));
    }
  }

  // Check for serial input
  while (Serial.available())
  {
    // Queue input for processing
    h.addCommandChar(Serial.read());
  }
}

// Return -1 if invalid
int getIdxFromString(const char *idxStr)
{
  int i = atoi(idxStr);
  if (i < 0 || i >= int(NUM_CHANNELS))
  {
    Serial.print(F("ERROR: channel must be < "));
    Serial.println(NUM_CHANNELS);
    return -1;
  }
  return i;
}

void (*resetFunc)(void) = 0; // create a standard reset function
void reset(const ParameterLookup &params) { resetFunc(); }

// Set dac channel (param 1) to voltage (param 2)
void setDAC(const ParameterLookup &params)
{
  float newVal = atof(params[2]);
  int idx = getIdxFromString(params[1]);
  if (idx < 0)
    return;

  float writtenVal = getDAC().setDACChannel(idx, newVal);

  Serial.println(writtenVal, PRINT_DIGITS);
}

void readADC(const ParameterLookup &params)
{
  int idx = getIdxFromString(params[1]);
  if (idx < 0)
    return;

  Serial.println(getADC().setAndReadADC(idx), PRINT_DIGITS);
}

void identify(const ParameterLookup &)
{
  Serial.println(F("GIO_GENERAL"));
}

// Return the git version string
// Expects 0 params
void gitVersion(const ParameterLookup &) { Serial.println(F(LATEST_HASH)); }

void register_commands()
{
  h.registerCommand(COMMANDHANDLER_HASH("READ?"), 1, readADC);
  h.registerCommand(COMMANDHANDLER_HASH("OUTP"), 2, setDAC); // dac_ch, v
  h.registerCommand(COMMANDHANDLER_HASH("*RST"), 0, reset);
  h.registerCommand(COMMANDHANDLER_HASH("*VER"), 0, gitVersion);
  h.registerCommand(COMMANDHANDLER_HASH("*VER?"), 0, gitVersion);
  h.registerCommand(COMMANDHANDLER_HASH("*IDN"), 0, identify);
  h.registerCommand(COMMANDHANDLER_HASH("*IDN?"), 0, identify);
}
