
#include "Arduino.h"
#include "GeneralADCDAC.h"

void setup()
{
  Serial.begin(57600);

  setupChips();
};

void loop()
{
  delay(300);
  auto reading = getADC().setAndReadADC(0);
  getDAC().setDACChannel(0, reading);

  Serial.print("ADC reading: ");
  Serial.println(reading, 6);
}
