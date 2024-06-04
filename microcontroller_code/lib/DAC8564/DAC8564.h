#include <SPI.h>

#include "Arduino.h"

// # define speedMaximum 50000000 // maximum clock speed in Hz. if arduino's
// clock is slower, that clock speed will be used # define dataOrder MSBFIRST //
// most significant bit first i.e. read left to right, not right to left #
// define dataMode SPI_MODE2 // transfer active when sync signal goes low, clock
// idle state is high

class DAC8564 {
 public:
  int cs;
  int enable;
  int ldac;
  bool use_int_ref;
  float v_ext_ref;
  float v_ref;
  SPISettings spi_settings;
  const float VINTREF = 2.5;

  DAC8564(int cs_pin, int enable_pin, int ldac_pin, bool use_int_ref_bool,
          float ref_voltage, SPISettings spi_settings)
      : cs(cs_pin),
        enable(enable_pin),
        ldac(ldac_pin),
        use_int_ref(use_int_ref_bool),
        v_ext_ref(ref_voltage),
        spi_settings(spi_settings) {
    if (use_int_ref) {
      v_ref = VINTREF;
    } else {
      v_ref = v_ext_ref;
    };
  };

  void init() {
    // initialises the DAC for SPI communication
    digitalWrite(ldac, LOW);
    digitalWrite(enable, LOW);
    delayMicroseconds(100);
    // externalRef();
    initRef_();  // initialise DAC's internal reference register
  }

  void internalRef() {
    uint8_t command_word = createCommandWord_(0, 0, 1);
    uint16_t data = 1 << 12;
    command_(command_word, data);
    v_ref = VINTREF;
  }

  void externalRef() {
    uint8_t command_word = createCommandWord_(0, 0, 1);
    uint16_t data = 2 << 12;
    command_(command_word, data);
    v_ref = 4.096;
  }

  void powerDownChannel(int channel, int impedence_mode) {
    uint8_t command_word = createCommandWord_(1, channel, 1);
    uint16_t data = impedence_mode
                    << 14;  // 0: X, 1: 1kOhm, 2: 100kOhm, 3: High-Z
    command_(command_word, data);
  }

  void writeDACBuffer(int channel, double voltage) {
    uint8_t command_word = createCommandWord_(0, channel, 0);
    command_(command_word, voltsToMu(voltage));
  }

  void writeDACBuffer(int channel, uint16_t voltage) {
    uint8_t command_word = createCommandWord_(0, channel, 0);
    command_(command_word, voltsToMu(voltage));
  }

  void writeDACBufferMu(int channel, uint16_t voltage) {
    writeDACBuffer(channel, voltage);
  }

  void setDACChannel(int channel, double voltage) {
    uint8_t command_word = createCommandWord_(2, channel, 0);
    command_(command_word, voltsToMu(voltage));
  }

  void setDACChannelMu(int channel, uint16_t voltage) {
    uint8_t command_word = createCommandWord_(2, channel, 0);
    command_(command_word, voltage);
    // Serial.print("setting voltage: ");
    // Serial.println(voltage);
  }

  // void setDACChannelMu(int channel, uint16_t voltage) {
  //   setDACChannel(channel, voltage);
  // }

  void loadAllDACS() {
    digitalWrite(ldac, HIGH);
    delayMicroseconds(1);
    digitalWrite(ldac, LOW);
  }

  inline uint16_t voltsToMu(float volts) {
    return uint16_t(65535.0 * (volts + v_ref) / (2.0 * v_ref));
  }

  inline float muToVolts(uint16_t volts) {
    return float(volts * ((2 * VINTREF) / 65535.0) - VINTREF);
  }

  void sweepDAC(int ch, float start, float stop, float step, int tDelay) {
    for (float i = start; i <= stop; i = i + step) {
      setDACChannel(ch, i);
      delayMicroseconds(tDelay);
    }
  }

  void sweepDACMu(int ch, uint16_t start, uint16_t stop, uint16_t step,
                  int tDelay) {
    for (uint16_t i = start; i <= stop; i = i + step) {
      setDACChannel(ch, i);
      delayMicroseconds(tDelay);
    }
  }

  void sweepDown(int ch, float start, float stop, float step, int tDelay) {
    for (float i = start; i >= stop; i = i - step) {
      setDACChannel(ch, i);
      delayMicroseconds(tDelay);
    }
  }

  void sweepDownMu(int ch, uint16_t start, uint16_t stop, uint16_t step,
                   int tDelay) {
    for (uint16_t i = start; i >= stop; i = i - step) {
      setDACChannel(ch, i);
      delayMicroseconds(tDelay);
    }
  }

 private:
  void command_(uint8_t command, uint16_t data) {
    // send a command word and data to the dac
    SPI.beginTransaction(
        spi_settings);      // gets the arduino ready for a SPI transaction
    digitalWrite(cs, LOW);  // get the chip ready for SPI transaction
    // delayMicroseconds(1);
    SPI.transfer(command);  // send the 8-bit command word
    SPI.transfer16(data);   // send the 16-bit data
    delayMicroseconds(1);
    digitalWrite(cs, HIGH);  // reset chip select pin
    SPI.endTransaction();    // finish SPI transaction
  }

  uint8_t createCommandWord_(uint8_t mode, uint8_t channel, bool power_down) {
    uint8_t addr_bits = 0;          // we're not using the address select
    uint8_t mode_bits = mode << 4;  // 0=write, 1=write&load,
                                    // 2=write&load all, 3 for daisy chaining
    uint8_t channel_bits = channel << 1;  // dac channels 0-3
    // power down controls internal reference or dac power depending on bits
    // 15-12
    uint8_t command_word = addr_bits | mode_bits | channel_bits | power_down;
    return command_word;
  }

  void initRef_() {
    if (use_int_ref) {
      internalRef();
    } else {
      externalRef();
    }
  }
};