#include "Arduino.h"
#include "SPI.h"

// # define speedMaximum 50000000 // maximum clock speed in Hz. if arduino's
// clock is slower, that clock speed will be used # define dataOrder
// MSBFIRST // most significant bit first i.e. read left to right, not right
// to left # define dataMode SPI_MODE2 // transfer active when sync signal
// goes low, clock idle state is high

class ADS8684
{
public:
  uint8_t cs;
  uint8_t rst;
  SPISettings spi_settings;
  const float VINTREF = 4.096;
  const uint16_t MAX_BITS = __UINT16_MAX__; // 65535, the maximum value for a 16-bit ADC
  float range_high = 2.5 * VINTREF;
  float range_low = -range_high;
  uint16_t mu_0 = voltsToMu(0);

  // FIXME: check for rule of three
  ADS8684(uint8_t cs_pin, uint8_t rst_pin, SPISettings spi_settings)
      : cs(cs_pin), rst(rst_pin), spi_settings(spi_settings) {}

  void init()
  {
    pinMode(cs, OUTPUT); // need to set our CS pins to output
    pinMode(rst, OUTPUT);
    digitalWrite(rst, HIGH);
    delay(1);
    digitalWrite(rst, LOW);
    delay(1);
    digitalWrite(rst, HIGH);
  }

  void setADCChannel(uint8_t ch) { command_(getCommandWord(ch)); }

  // Read the value of the currently selected ADC channel
  float readCurrentADCChannel() { return muToVolts(readCurrentADCChannelMu()); }

  inline uint16_t readCurrentADCChannelMu() { return command_(0); }

  // Read the voltage from a specific ADC channel. Note that this will leave the
  // ADC channel set to the specified channel.
  float setAndReadADC(uint8_t ch)
  {
    setADCChannel(ch);
    return readCurrentADCChannel();
  }

  uint16_t setAndReadADCMu(uint8_t ch)
  {
    setADCChannel(ch);
    return readCurrentADCChannelMu();
  }

  // range is a per-channel thing but I haven't got round to coding that yet
  // so they all have to be the same for now TODO
  void setRange(uint8_t range)
  {
    setChannelRange(0, range);
    setChannelRange(1, range);
    setChannelRange(2, range);
    setChannelRange(3, range);
  }

  // void pwrDnChannel(int ch) { program_(getPwrDnWord(ch)); }

  uint16_t voltsToMu(float volts)
  {
    return uint16_t(MAX_BITS * (volts - range_low) / (range_high - range_low));
  }

  float muToVolts(uint16_t volts)
  {
    return float((volts * (range_high - range_low) / MAX_BITS) + range_low);
  }

  uint16_t voltsDiffToMu(float v_diff) { return voltsToMu(v_diff) - mu_0; }

private:
  void setChannelRange(uint8_t ch, uint8_t range)
  {
    // Set the range for a specific channel Note that this saves a new global
    // range calibration, and will therefore affect all channels. If we want to
    // set ranges per-channel, we should therefore change this code.
    program_(getRangeWord(ch, range));
    getRange_(range);
    mu_0 = voltsToMu(0.0);
  }

  uint16_t command_(uint16_t command_word)
  {
    // like dac command, but for writing to and reading from the adc
    SPI.beginTransaction(spi_settings);
    digitalWrite(cs, LOW);
    SPI.transfer16(command_word);
    uint16_t result = SPI.transfer16(0);
    digitalWrite(cs, HIGH);
    SPI.endTransaction();
    return result;
  }

  uint16_t getCommandWord(String command)
  {
    if (command == "cont")
    {
      return 0x0000;
    }
    else if (command == "standby")
    {
      return 0x8200;
    }
    else if (command == "pwr_dn")
    {
      return 0x8300;
    }
    else if (command == "rst_reg")
    {
      return 0x8500;
    }
    else if (command == "auto_ch")
    {
      return 0xA000;
    }
    else if (command == "ch0")
    {
      return 0xC000;
    }
    else if (command == "ch1")
    {
      return 0xC400;
    }
    else if (command == "ch2")
    {
      return 0xC800;
    }
    else if (command == "ch3")
    {
      return 0xCC00;
    }
    else
    {
      return 0x0000;
    }
  }

  uint16_t getCommandWord(uint8_t channel)
  {
    switch (channel)
    {
    case 0:
      return 0xC000;
    case 1:
      return 0xC400;
    case 2:
      return 0xC800;
    case 3:
      return 0xCC00;
    default:
      return 0x0000;
    }
  }

  void program_(uint16_t command_word)
  {
    // like dac command, but for writing to and reading from the adc
    SPI.beginTransaction(spi_settings);
    digitalWrite(cs, LOW);
    SPI.transfer16(command_word);
    SPI.transfer(0);
    digitalWrite(cs, HIGH);
    SPI.endTransaction();
  }

  // uint16_t getPwrDnWord(uint8_t ch) { return (0x0200 << 1) + ch; } // this is
  // wrong

  uint16_t getRangeWord(uint8_t ch, uint8_t range)
  {
    return ((ch + 5) << 9) + (1 << 8) + range;
  }

  void getRange_(uint8_t range_int)
  {
    switch (range_int)
    {
    case 0:
      range_high = 2.5 * VINTREF;
      range_low = -range_high;
      break;
    case 1:
      range_high = 1.25 * VINTREF;
      range_low = -range_high;
      break;
    case 2:
      range_high = 0.625 * VINTREF;
      range_low = -range_high;
      break;
    case 5:
      range_high = 2.5 * VINTREF;
      range_low = 0;
      break;
    case 6:
      range_high = 1.25 * VINTREF;
      range_low = 0;
      break;
    default:
      range_high = 2.5 * VINTREF;
      range_low = -range_high;
      break;
    };
  };
};
