#include <ADS8684.h>
#include <DAC8564.h>
#include <OSFS.h>
#include <SPI.h>
#include <stdio.h>
#include <stdlib.h>

#include "Arduino.h"
#include "CommandHandler.h"

struct Settings
{
  uint16_t wait_time_us;
  float adc_value;
  float dac_value;
  float gain;
};

class Setter
{
public:
  const uint8_t DAC_CH;
  const uint8_t ADC_CH;
  DAC8564 dac;
  ADS8684 adc;
  OSFS::result r;
  Settings settings;
  char file_name[5];

  Setter(uint8_t dac_ch, uint8_t adc_ch, DAC8564 dac, ADS8684 adc)
      : DAC_CH(dac_ch), ADC_CH(adc_ch), dac(dac), adc(adc) {

        };

  void init()
  {
    itoa(DAC_CH, file_name, 10);
    r = OSFS::getFile(file_name, settings);
    if (r ==
        OSFS::result::UNFORMATTED)
    { // if the EEPROM isn't formatted, do that
      OSFS::format();
    };
    if (r == OSFS::result::FILE_NOT_FOUND)
    {
      OSFS::format();
      settings = {100, 0.0, 0.0};
      OSFS::newFile(file_name, settings,
                    true); // write default settings if now already set
    }
    else
    {
      OSFS::getFile(file_name, settings);
    };
  };

  void setDAC(float v) { dac.setDACChannel(DAC_CH, v); };

  void setAndStoreDAC(float v)
  {
    setDAC(v);
    settings.dac_value = v;
    OSFS::newFile(file_name, settings, true);
  }

  void readCurrentADCChannel()
  {
    Serial.print("ADC value: ");
    Serial.println(adc.setAndReadADC(ADC_CH));
  }

  void readAndStoreADC()
  {
    settings.adc_value = adc.setAndReadADC(ADC_CH);
    OSFS::newFile(file_name, settings, true);
  }

  void printSettings()
  {
    Serial.print("DAC value: ");
    Serial.println(settings.dac_value);
    Serial.print("ADC value: ");
    Serial.println(settings.adc_value);
  }
};
