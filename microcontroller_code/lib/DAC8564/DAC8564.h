#include <SPI.h>

#include "Arduino.h"

// # define speedMaximum 50000000 // maximum clock speed in Hz. if arduino's
// clock is slower, that clock speed will be used # define dataOrder MSBFIRST //
// most significant bit first i.e. read left to right, not right to left #
// define dataMode SPI_MODE2 // transfer active when sync signal goes low, clock
// idle state is high

SPISettings mySetting(50000000, MSBFIRST,
                      SPI_MODE2);  // settings to pass to SPI.beginTransaction

uint8_t commandOn = 4;  // command word to power on the DAC
uint8_t commandWrite =
    3;  // command word to write to DAC register and update the value
uint8_t commandREF = 8;  // command word to initialise the internal reference
                         // register (need to do this at setup)
uint8_t addr;            // for choosing the DAC address
uint8_t CS;              // for choosing the chip select pin

class DAC8564 {
 public:
  int cs;
  int enable;
  int ldac;
  bool use_int_ref;
  float v_ext_ref;
  float v_ref;
  const float VINTREF = 2.5;
  DAC8564(int cs_pin, int enable_pin, int ldac_pin, bool use_int_ref_bool,
          float ref_voltage)
      : cs(cs_pin),
        enable(enable_pin),
        ldac(ldac_pin),
        use_int_ref(use_int_ref_bool),
        v_ext_ref(ref_voltage) {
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
    delayMicroseconds(1);
    externalRef();
    // initRef_();  // initialise DAC's internal reference register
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
    Serial.print("command_word:");
    Serial.println(command_word);
    Serial.print("data:");
    Serial.println(data);
    command_(command_word, data);
    v_ref = v_ext_ref;
  }

  void powerDownChannel(int channel, int impedence_mode) {
    uint8_t command_word = createCommandWord_(0, channel, 1);
    uint16_t data = impedence_mode
                    << 14;  // 0: X, 1: 1kOhm, 2: 100kOhm, 3: High-Z
    command_(command_word, data);
  }

  void writeDACBuffer(int channel, float voltage) {
    uint8_t command_word = createCommandWord_(0, channel, 0);
    command_(command_word, voltsTo16Bit(voltage));
  }

  void setDACChannel(int channel, float voltage) {
    uint8_t command_word = createCommandWord_(1, channel, 0);
    command_(command_word, voltsTo16Bit(voltage));
  }

  void loadAllDACS() {
    digitalWrite(ldac, HIGH);
    delayMicroseconds(1);
    digitalWrite(ldac, LOW);
  }

  // uint16_t voltsTo16Bit(float volts) {
  //   float v_frac = (volts + 4.096) / (2.0 * 4.096);
  //   uint16_t voltage_int = 65535.0 * v_frac;
  //   return voltage_int;
  // }

  inline uint16_t voltsTo16Bit(float volts) {
    return uint16_t(65535.0 * (volts + v_ref) / (2.0 * v_ref));
  }

 private:
  void command_(uint8_t command, uint16_t data) {
    // send a command word and data to the dac
    SPI.beginTransaction(
        mySetting);         // gets the arduino ready for a SPI transaction
    digitalWrite(cs, LOW);  // get the chip ready for SPI transaction
    SPI.transfer(command);  // send the 8-bit command word
    SPI.transfer16(data);   // send the 16-bit data
    delayMicroseconds(1);
    digitalWrite(cs, HIGH);  // reset chip select pin
    SPI.endTransaction();    // finish SPI transaction
  }

  uint8_t createCommandWord_(uint8_t mode, uint8_t channel, bool power_down) {
    uint8_t mode_bits = mode << 6;  // 0=write, 1=write&load,
                                    // 2=write&load all, 3 for daisy chaining
    uint8_t channel_bits = channel << 1;  // dac channels 0-3
    // power down controls internal reference or dac power depending on bits
    // 15-12
    uint8_t command_word = mode_bits | channel_bits | power_down;
    return command_word;
  }

  void initRef_() {
    if (use_int_ref) {
      internalRef();
    } else {
      externalRef();
    }
  };
  // void setDACVal(uint8_t ch, uint16_t val) {
  //   // for setting a DAC value. last 8 bits are always 0
  //   dacCommand_(commandWrite, ch, val, 0);
  // }

  // uint16_t createADCWord(uint8_t addr) {  // create the 12 bit command word
  // for
  //                                         // the adc, plus 4 ignore
  //   // written to the control register
  //   uint16_t seqBit = 0 << 14;  // we're not using the sequence function
  //   uint16_t addBits =
  //       addr << 10;            // four bit adc address for the **NEXT**
  //       conversion
  //   uint16_t pm1Bit = 1 << 9;  // set the power mode to normal (always on)
  //   uint16_t pm0Bit = 1 << 8;  // set the power mode to normal (always on)
  //   uint16_t shadowBit = 0 << 7;  // we're not using the shadow regiser
  //   uint16_t triBit = 1 << 6;  // 0 sets ADCout to three-state at end of
  //   transfer.
  //                              // 1 sets it to the value of the add3 bit
  //   uint16_t rangeBit =
  //       0
  //       << 5;  // 0 for range 0-2Vref, 1 for 0 to Vref for the **NEXT**
  //       conversion
  //   uint16_t codingBit =
  //       1 << 4;  // 0 to output twos complement, 1 for straight binary
  //   uint16_t adcWord = zero | writeBit | seqBit | addBits | pm1Bit | pm0Bit
  //   |
  //                      shadowBit | triBit | rangeBit |
  //                      codingBit;  // bitwise or to compose the command
  //                      word
  //   return adcWord;
  // }

  // uint16_t readADC(uint8_t addr) {
  //   // like dac command, but for writing to and reading from the adc
  //   uint16_t adcWord = createADCWord(addr);
  //   SPI.beginTransaction(mySetting);
  //   digitalWrite(ASYNC, LOW);
  //   uint16_t result = SPI.transfer16(adcWord);
  //   digitalWrite(ASYNC, HIGH);
  //   SPI.endTransaction();
  //   return result;
  // }

  // uint16_t getADCAddress(uint16_t val) {
  //   uint16_t mask = 15 << 12;
  //   uint16_t result = (val & mask) >> 12;
  //   return result;
  // }

  // uint16_t getADCValue(uint16_t val) {
  //   uint16_t mask = ~(15 << 12);
  //   uint16_t result = (val & mask);
  //   return result;
  // }

  // void readAndPrint(
  //     uint8_t addr) {  // read vales from an analog in pin on the arduino
  //     and from
  //                      // the adc, and write to serial
  //   uint16_t result_ext = readADC(addr);  // read with AD5590 ADC
  //   uint16_t readAddr = getADCAddress(result_ext);
  //   uint16_t readVal = getADCValue(result_ext);
  //   int result_int = analogRead(sensorPin);  // read with arduino ADC
  //   delay(200);
  //   Serial.print("arduino read value: ");
  //   Serial.println(result_int);
  //   Serial.print("AD5590 read address: ");
  //   Serial.println(readAddr);
  //   Serial.print("AD5590 read value: ");
  //   Serial.println(readVal);
  // }

  // void sendADCVal(
  //     uint8_t addr) {  // read vales from an analog in pin on the arduino
  //     and from
  //                      // the adc, and write to serial
  //   uint16_t result_ext = readADC(addr);  // read with AD5590 ADC
  //   uint16_t readVal = getADCValue(result_ext);
  //   Serial.println(readVal);
  // }

  // int sweepDAC(uint8_t ch, uint16_t min, uint16_t max, uint16_t step,
  //              int tDelay) {
  //   for (uint16_t i = min; i <= max; i = i + step) {
  //     setDACVal(ch, i);
  //     delayMicroseconds(tDelay);
  //   }
  // }
};