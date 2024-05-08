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

void nameTest(int CS_DAC) {
  Serial.begin(115200);  // initialise serial communication
  Serial.print("DAC CS pin is: ");
  Serial.println(CS_DAC);
}

// void setupChip() {
//   // initialises the DAC for SPI communication
//   pinMode(DSYNC1, OUTPUT);  // need to set our CS pins to output
//   pinMode(DSYNC2, OUTPUT);
//   pinMode(ASYNC, OUTPUT);
//   SPI.begin();                 // setup SPI (set pins to in/out etc)
//   digitalWrite(DSYNC2, HIGH);  // CS pins need to start high
//   digitalWrite(ASYNC, HIGH);
//   setupRef();  // initialise DAC's internal reference register

//   // need to send the ADC zeros at the start to clear it.
//   SPI.beginTransaction(mySetting);
//   digitalWrite(ASYNC, LOW);
//   SPI.transfer16(0);
//   digitalWrite(ASYNC, HIGH);
//   SPI.endTransaction();
// }

// void setupRef() {
//   // to initialise the internal reference register. last bit must be 1.
//   dacCommand_(commandREF, 15, 0, 1);
//   dacCommand_(commandREF, 16, 0, 1);
// }

// void dacCommand_(uint8_t command, uint8_t ch, uint16_t val, uint8_t LSB) {
//   // send commands to the dac. channels 0-7 and 8-16 are on addresses 0-7
//   // respectively, and distinguished by which DSYNC pin is used
//   if (ch ==
//       15) {  // address 15 selects all channels on selected set of dac
//       channels
//     CS = DSYNC1;
//     addr = ch;
//   } else if (ch ==
//              16) {  // I chose to use 16 to represent all channels of DAC8-16
//     CS = DSYNC2;
//     addr = 15;
//   } else if (ch < 8) {  // if the channel number < 8 then we need to use
//   DSYNC1
//     CS = DSYNC1;
//     addr = ch;
//   } else {
//     CS = DSYNC2;  // if the channel number >= 8 then we need to use DSYNC2
//     addr = ch - 8;
//   }
//   uint16_t addrData = (addr << 12) | val;
//   SPI.beginTransaction(
//       mySetting);         // gets the arduino ready for a SPI transaction
//   digitalWrite(CS, LOW);  // get the chip ready for SPI transaction
//   SPI.transfer(command);  // first four bits are ignored, next 4 bits are the
//                           // command word
//   SPI.transfer16(
//       addrData);  // next four bits are the address, then 12 bits of dac data
//   SPI.transfer(LSB);  // last 8 bits are ignored, apart from the last bit if
//                       // setting the reference register
//   digitalWrite(CS, HIGH);  // finish SPI transaction
//   SPI.endTransaction();    // finish SPI transaction
// }

// void setDACVal(uint8_t ch, uint16_t val) {
//   // for setting a DAC value. last 8 bits are always 0
//   dacCommand_(commandWrite, ch, val, 0);
// }

// uint16_t createADCWord(uint8_t addr) {  // create the 12 bit command word for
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
//   uint16_t adcWord = zero | writeBit | seqBit | addBits | pm1Bit | pm0Bit |
//                      shadowBit | triBit | rangeBit |
//                      codingBit;  // bitwise or to compose the command word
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
//     uint8_t addr) {  // read vales from an analog in pin on the arduino and
//     from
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
//     uint8_t addr) {  // read vales from an analog in pin on the arduino and
//     from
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