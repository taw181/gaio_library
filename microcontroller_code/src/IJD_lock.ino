#include <relocker.h>

#include "CommandHandler.h"

const uint8_t CS_ADC = 2; // chip select / sync pin out channel for ADC
const uint8_t ADC_RST = 7;

const uint8_t CS_DAC = 8; // chip select / sync pin out channel for DAC
const uint8_t LDAC = 9;   //
const uint8_t DAC_ENABLE = 10;

const SPISettings SPI_SETTINGS(
    50000000, MSBFIRST,
    SPI_MODE2); // settings to pass to SPI.beginTransaction

ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);

relocker relockers[4] = {relocker(0, 0, dac, adc), relocker(1, 1, dac, adc),
                         relocker(2, 2, dac, adc), relocker(3, 3, dac, adc)};

CommandHandler<9> h;

commandFunction relock;
commandFunction calibrate;
commandFunction setDAC;
commandFunction readADC;
commandFunction reset;
commandFunction sweep;
commandFunction setScanSettings;
commandFunction setLockSettings;
commandFunction printSettings;

void setup()
{
  Serial.begin(57600);
  setupChips();

  // adc.setChannelRange(1, 0);
  adc.setADCChannel(1);

  resetOutputs();

  h.registerCommand(COMMANDHANDLER_HASH("relock"), 1,
                    relock); // ch
  h.registerCommand(COMMANDHANDLER_HASH("cal"), 1, calibrate);
  h.registerCommand(COMMANDHANDLER_HASH("read"), 1,
                    readADC);                               // ch
  h.registerCommand(COMMANDHANDLER_HASH("set"), 2, setDAC); // dac_ch, v
  h.registerCommand(COMMANDHANDLER_HASH("reset"), 0, reset);
  h.registerCommand(COMMANDHANDLER_HASH("sweep"), 5,
                    sweep); // ch, min, max, step, delay
  h.registerCommand(COMMANDHANDLER_HASH("setscan"), 4,
                    setScanSettings); // ch, max, min, steps
  h.registerCommand(
      COMMANDHANDLER_HASH("setlock"), 4,
      setLockSettings);                                              // ch, window_frac, min_diff, v_low_threshold
  h.registerCommand(COMMANDHANDLER_HASH("print"), 1, printSettings); // ch
};

void loop()
{
  // put your main code here, to run repeatedly:

  // Check for commands
  if (h.commandWaiting())
  {
    // Execute first waiting command
    CommandHandlerReturn result = h.executeCommand();

    // Report any errors
    switch (result)
    {
    case CommandHandlerReturn::COMMAND_NOT_FOUND:

      Serial.println(F("Command not found"));
      break;

    case CommandHandlerReturn::WRONG_NUM_OF_PARAMS:

      Serial.println(F("Wrong number of params"));
      break;

    default:

      Serial.print(F("Error code "));
      Serial.println(int(result));
    }
  }

  for (uint8_t i = 0; i < 4; i++)
  {
    relocker r = relockers[i];
    r.run();
  }

  // Check for serial input
  while (Serial.available())
  {
    // Queue input for processing
    h.addCommandChar(Serial.read());
  }
}

void setupChips()
{
  SPI.begin();                // setup SPI (set pins to in/out etc)
  digitalWrite(CS_ADC, HIGH); // CS pins need to start high
  digitalWrite(CS_DAC, HIGH);

  dac.init();
  resetOutputs();
  adc.init();
}

void resetOutputs() { dac.resetOutputs(); }

int readSerial()
{
  // Serial.print("checking for state... ");
  if (Serial.available() > 0)
  {
    return Serial.parseInt();
  }
  else
  {
    return 0;
  }
}

void reset(const ParameterLookup &params) { resetOutputs(); }

void setScanSettings(const ParameterLookup &params)
{
  relockers[atoi(params[1])].settings.v_max = atof(params[2]);
  relockers[atoi(params[1])].settings.v_min = atof(params[3]);
  relockers[atoi(params[1])].settings.n_steps = atoi(params[4]);
}

void setLockSettings(const ParameterLookup &params)
{
  relockers[atoi(params[1])].settings.window_frac = atof(params[2]);
  relockers[atoi(params[1])].settings.min_diff = atof(params[3]);
  relockers[atoi(params[1])].settings.v_low_threshold = atof(params[4]);
}

void setDAC(const ParameterLookup &params)
{
  // set dac channel (param 1) to voltage (param 2)
  dac.setDACChannel(atoi(params[1]), atof(params[2]));
}

// void sweep(const ParameterLookup& params) {
//   uint8_t ch = atoi(params[1]);
//   float v_min = atof(params[2]);
//   float v_max = atof(params[3]);
//   float v_step = atof(params[4]);
//   uint32_t freq = atoi(params[5]);
//   uint32_t n_steps = uint32_t((v_max - v_min) / v_step);
//   int32_t delay_0 = int32_t(1000000 / (freq * n_steps * 2)) - 91;
//   uint32_t delay = (delay_0 > 0) ? delay_0 : 0;
//   bool sweeping = true;

//   while (sweeping) {
//     dac.sweepDAC(ch, v_min, v_max, v_step, delay);
//     dac.sweepDAC(ch, v_max, v_min, v_step, delay);
//     if (readSerial() == 1) {  // user can stop the sweeping by sending a 1.
//     only
//                               // checks every 10 ramps
//       sweeping = false;
//       dac.setDACChannel(ch, 0.0);
//       return;
//     }
//   }
// }

void sweep(const ParameterLookup &params)
{
  uint8_t dac_ch = atoi(params[1]);
  float v_min = atof(params[2]);
  float v_max = atof(params[3]);
  float v_step = atof(params[4]);
  uint32_t freq = atoi(params[5]);
  uint32_t n_steps = uint32_t((v_max - v_min) / v_step);
  int32_t delay_0 = int32_t(1000000 / (freq * n_steps * 2));
  uint32_t delay = (delay_0 > 0) ? delay_0 : 0;
  uint16_t voltages_mu[n_steps];
  uint16_t v_min_mu = dac.voltsToMu(v_min);
  uint16_t v_step_mu = dac.voltsToMu(v_step) - dac.voltsToMu(0);
  for (uint32_t i = 0; i < n_steps; i++)
  {
    voltages_mu[i] = dac.voltsToMu(v_min + v_step * i);
  }
  bool sweeping = true;

  while (sweeping)
  {
    for (uint32_t i = 0; i < n_steps; i++)
    {
      dac.setDACChannelMu(dac_ch, voltages_mu[i]);
      delayMicroseconds(delay);
    };
    for (uint32_t i = 1; i <= n_steps; i++)
    {
      dac.setDACChannelMu(dac_ch, voltages_mu[n_steps - i]);
      delayMicroseconds(delay);
    };

    if (readSerial() == 1)
    { // user can stop the sweeping by sending a 1.
      // only checks every 10 ramps
      sweeping = false;
      dac.setDACChannel(dac_ch, 0.0);
      return;
    }
  }
}

void printSettings(const ParameterLookup &params)
{
  relockers[atoi(params[1])].printSettings();
  // r.printSettings();
}

void calibrate(const ParameterLookup &params)
{
  relockers[atoi(params[1])].calibrate();
  // r.calibrate();
}

void readADC(const ParameterLookup &params)
{
  adc.setADCChannel(atoi(params[1]));
  adc.readAndPrint(atoi(params[1]));
}

void relock(const ParameterLookup &params)
{
  relockers[atoi(params[1])].relock();
  // r.relock();
}
