#include "Arduino.h"
#include "SPI.h"

// # define speedMaximum 50000000 // maximum clock speed in Hz. if arduino's
// clock is slower, that clock speed will be used # define dataOrder
// MSBFIRST // most significant bit first i.e. read left to right, not right
// to left # define dataMode SPI_MODE2 // transfer active when sync signal
// goes low, clock idle state is high

class ADS8684 {
 public:
  int cs;
  int rst;
  SPISettings spi_settings;
  const float VINTREF = 4.096;
  const float RANGE = 2.5;  // TODO: programme this
  ADS8684(int cs_pin, int rst_pin, SPISettings spi_settings)
      : cs(cs_pin), rst(rst_pin), spi_settings(spi_settings) {}

  void init() {
    // initialises the AD5590 for SPI communication
    digitalWrite(rst, HIGH);
  }

  void setADCChannel(uint8_t ch) { command_(getCommandWord(ch)); }

  float readADC() { return muToVolts(command_(0)); }

  uint16_t readADCMu() { return command_(0); }

  float setAndReadADC(uint8_t ch) {
    setADCChannel(ch);
    return readADC();
  }

  uint16_t setAndReadADCMu(uint8_t ch) {
    setADCChannel(ch);
    return readADCMu();
  }

  void readAndPrint(int ch) {
    uint16_t v = setAndReadADCMu(ch);
    Serial.print("read adc 0: ");
    Serial.print(v);
    Serial.print(", volts: ");
    Serial.println(muToVolts(v));
  }

  inline float muToVolts(uint16_t volts) {
    return float(volts * ((2 * VINTREF) / 65535.0) - VINTREF) * RANGE;
  }

 private:
  uint16_t command_(uint16_t command_word) {
    // like dac command, but for writing to and reading from the adc
    SPI.beginTransaction(spi_settings);
    digitalWrite(cs, LOW);
    SPI.transfer16(command_word);
    uint16_t result = SPI.transfer16(0);
    digitalWrite(cs, HIGH);
    SPI.endTransaction();
    return result;
  }

  uint16_t getCommandWord(String command) {
    if (command == "cont") {
      return 0x0000;
    } else if (command == "standby") {
      return 0x8200;
    } else if (command == "pwr_dwn") {
      return 0x8300;
    } else if (command == "rst_reg") {
      return 0x8500;
    } else if (command == "auto_ch") {
      return 0xA000;
    } else if (command == "ch0") {
      return 0xC000;
    } else if (command == "ch1") {
      return 0xC400;
    } else if (command == "ch2") {
      return 0xC800;
    } else if (command == "ch3") {
      return 0xCC00;
    } else {
      return 0x0000;
    }
  }

  uint16_t getCommandWord(int channel) {
    switch (channel) {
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
};

// int sweepDAC(uint8_t ch, uint16_t min, uint16_t max, uint16_t step,
//              int tDelay) {
//   for (uint16_t i = min; i <= max; i = i + step) {
//     setDACVal(ch, i);
//     delayMicroseconds(tDelay);
//   }
// }