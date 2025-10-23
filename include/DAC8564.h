#pragma once

#include <SPI.h>

#include "Arduino.h"

// # define speedMaximum 50000000 // maximum clock speed in Hz. if arduino's
// clock is slower, that clock speed will be used # define dataOrder MSBFIRST //
// most significant bit first i.e. read left to right, not right to left #
// define dataMode SPI_MODE2 // transfer active when sync signal goes low, clock
// idle state is high

class DAC8564
{
public:
  int cs;
  int enable;
  int ldac;
  bool use_int_ref;
  float v_ext_ref;
  float v_ref;
  SPISettings spi_settings;
  const float VINTREF = 2.5;
  const uint16_t MAX_BITS = __UINT16_MAX__; // 65535

  DAC8564(uint8_t cs_pin, uint8_t enable_pin, uint8_t ldac_pin,
          bool use_int_ref_bool, float ref_voltage, SPISettings spi_settings)
      : cs(cs_pin),
        enable(enable_pin),
        ldac(ldac_pin),
        use_int_ref(use_int_ref_bool),
        v_ext_ref(ref_voltage),
        spi_settings(spi_settings)
  {
    if (use_int_ref)
    {
      v_ref = VINTREF;
    }
    else
    {
      v_ref = v_ext_ref;
    };
  };

  // Explicitly prevent copying of this class. This should stop people
  // accidentally making copies, when they should be using references.
  DAC8564(const DAC8564 &) = delete;
  DAC8564 &operator=(const DAC8564 &) = delete;

  void init()
  {
    // initialises the DAC for SPI communication
    pinMode(cs, OUTPUT);
    pinMode(ldac, OUTPUT);
    pinMode(enable, OUTPUT);
    digitalWrite(ldac, LOW);
    digitalWrite(enable, LOW);
    delayMicroseconds(100);
    initRef_(); // initialise DAC's internal reference register
  }

  void internalRef()
  {
    uint8_t command_word = createCommandWord_(0, 0, 1);
    uint16_t data = 1 << 12;
    command_(command_word, data);
    v_ref = VINTREF;
  }

  void externalRef()
  {
    uint8_t command_word = createCommandWord_(0, 0, 1);
    uint16_t data = 2 << 12;
    command_(command_word, data);
    v_ref = v_ext_ref;
  }

  void powerDownChannel(uint8_t channel, uint8_t impedence_mode)
  {
    uint8_t command_word = createCommandWord_(1, channel, 1);
    uint16_t data = impedence_mode
                    << 14; // 0: X, 1: 1kOhm, 2: 100kOhm, 3: High-Z
    command_(command_word, data);
  }

  void writeDACBuffer(uint8_t channel, float voltage)
  {
    uint8_t command_word = createCommandWord_(0, channel, 0);
    command_(command_word, voltsToMu(voltage));
  }

  void writeDACBuffer(uint8_t channel, uint16_t voltage)
  {
    uint8_t command_word = createCommandWord_(0, channel, 0);
    command_(command_word, voltsToMu(voltage));
  }

  void writeDACBufferMu(uint8_t channel, uint16_t voltage)
  {
    writeDACBuffer(channel, voltage);
  }

  float setDACChannel(uint8_t channel, float voltage)
  {
    uint8_t command_word = createCommandWord_(2, channel, 0);
    uint16_t voltage_mu = voltsToMu(voltage);
    command_(command_word, voltage_mu);
    return muToVolts(voltage_mu);
  }

  uint16_t setDACChannelMu(uint8_t channel, uint16_t voltage_mu)
  {
    uint8_t command_word = createCommandWord_(2, channel, 0);
    command_(command_word, voltage_mu);
    return voltage_mu;
  }

  void loadAllDACS()
  {
    digitalWrite(ldac, HIGH);
    delayMicroseconds(1);
    digitalWrite(ldac, LOW);
  }

  uint16_t voltsToMu(float volts)
  {
    if (volts > v_ref)
    {
      volts = v_ref;
    }
    if (volts < -v_ref)
    {
      volts = -v_ref;
    }
    return uint16_t(65535.0 * (volts + v_ref) / (2.0 * v_ref));
  }

  
  uint16_t voltsDiffToMu(float volts)
  {
    return uint16_t(65535.0 * volts / (2.0 * v_ref));
  }

  inline float muToVolts(uint16_t volts)
  {
    return float(volts * ((2 * v_ref) / 65535.0) - v_ref);
  }

  // void sweepDAC(uint8_t ch, float start, float stop, float step,
  //               uint32_t tDelay)
  // {
  //   uint16_t start_mu = voltsToMu(start);
  //   uint16_t stop_mu = voltsToMu(stop);
  //   uint16_t step_mu = voltsToMu(step) - voltsToMu(0);
  //   uint16_t v_act = start_mu;
  //   if (start < stop)
  //   {
  //     for (uint16_t i = start_mu; i <= stop_mu; i = i + step_mu)
  //     {
  //       setDACChannelMu(ch, i);
  //       delayMicroseconds(tDelay);
  //     };
  //   }
  //   else
  //   {
  //     for (uint16_t i = start_mu; i <= stop_mu; i = i - step_mu)
  //     {
  //       setDACChannelMu(ch, i);
  //       delayMicroseconds(tDelay);
  //     }
  //   }
  // }

  void resetOutputs()
  {
    for (uint8_t i = 0; i <= 3; i++)
    {
      setDACChannel(i, 0.0);
    }
  }

private:
  void command_(uint8_t command, uint16_t data)
  {
    // send a command word and data to the dac
    SPI.beginTransaction(
        spi_settings);     // gets the arduino ready for a SPI transaction
    digitalWrite(cs, LOW); // get the chip ready for SPI transaction
    // delayMicroseconds(1);
    SPI.transfer(command); // send the 8-bit command word
    SPI.transfer16(data);  // send the 16-bit data
    delayMicroseconds(1);
    digitalWrite(cs, HIGH); // reset chip select pin
    SPI.endTransaction();   // finish SPI transaction
  }

  uint8_t createCommandWord_(uint8_t mode, uint8_t channel, bool power_down)
  {
    uint8_t addr_bits = 0;               // we're not using the address select
    uint8_t mode_bits = mode << 4;       // 0=write, 1=write&load,
                                         // 2=write&load all, 3 for daisy chaining
    uint8_t channel_bits = channel << 1; // dac channels 0-3
    // power down controls internal reference or dac power depending on bits
    // 15-12
    uint8_t command_word = addr_bits | mode_bits | channel_bits | power_down;
    return command_word;
  }

  void initRef_()
  {
    if (use_int_ref)
    {
      internalRef();
    }
    else
    {
      externalRef();
    }
  }
};