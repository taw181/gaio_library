#include <ADS8684.h>
#include <DAC8564.h>
#include <SPI.h>

// const int MOSI = 11; // spi pins automatically chosen by built-in SPI module
// const int MISO = 12; // needed if using custom SPI module
// const int SCLK = 13;

const int CS_ADC = 2;  // chip select / sync pin out channel for ADC
const int ADC_RST = 7;

const int CS_DAC = 8;  // chip select / sync pin out channel for DAC8-16
const int LDAC = 9;    //
const int DAC_ENABLE = 10;
const SPISettings SPI_SETTINGS(
    50000000, MSBFIRST,
    SPI_MODE2);  // settings to pass to SPI.beginTransaction

ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);

const float V = 3.0;

// int pin_state = 0;
// int last_pin_state = 0;

// const int VOLT = 32776;
// 1V for 16 bit 0-5V range
// const double V_MAX = 1.0 * VOLT;  // max voltage to apply
// const double V_MIN = 0.0 * VOLT;  // max voltage to apply
// const int N_STEPS = 200;          // number of steps in scan
// const double V_STEP = double(V_MAX - V_MIN) / double(N_STEPS);  // voltage
// step const float WINDOW_FRAC = 0.5; const int min_biggest_diff = 0.15 * VOLT;
// const int v_low_threshold = 1.1 * VOLT;
// const int v_lock_threshold = 1.19 * VOLT;

// bool auto_lock = true;
// // int AUTO_LOCK = 0

// int biggest_diff = 0;
// int ind_biggest_diff = N_STEPS;
// int v_low = 1.185 * VOLT;
// uint16_t read_voltages[N_STEPS] = {0};
// uint16_t set_voltages[N_STEPS] = {0};
// uint16_t set_point = 0;
// uint16_t read_IJD;
// uint16_t v_IJD;
// uint16_t set_voltage;
// int diff;
// int rise_min;
// int rise_max;
// int rise_voltage;
// int set_v_biggest_diff;
// int set_v_rise_voltage;

void setup() {
  Serial.begin(9600);
  setupChips();
  // dac.setDACChannel(3, 0.0);
  // dac.powerDownChannel(2, 1);
  // dac.powerDownChannel(3, 2);
  // dac.internalRef();
  // // dac.powerDownChannel(0, 0);
  // delay(10);
  // dac.setDACChannel(0, 1.0);
  // dac.setDACChannel(1, 0.1);
  // dac.setDACChannel(2, 0.2);
  // dac.setDACChannel(3, 0.3);
}
void loop() {
  uint16_t v;
  uint16_t v2;
  // delay(500);
  // dac.writeDACBuffer(3, 1.0);
  // dac.loadAllDACS();
  // delay(500);
  // dac.writeDACBuffer(3, 0.0);
  // dac.loadAllDACS();
  //   delay(500);false
  // dac.writeDACBuffer(3, -1.0);
  // dac.loadAllDACS();
  // delay(500);
  // dac.setDACChannel(0, 0.8*dac.v_ref);
  // dac.setDACChannel(1, 0.8*dac.v_ref);
  // delay(10);

  adc.setADCChannel(0);
  // v = adc.readADC();
  // Serial.print("read adc: ");
  // Serial.println(v);

  delay(500);
  dac.setDACChannel(1, 4);
  delay(10);

  v = adc.setAndReadADC(0);
  Serial.print("read adc 0: ");
  Serial.print(v);
  Serial.print(", volts: ");
  Serial.println(adc.sixteenBitToVolts(v));

  v = adc.setAndReadADC(1);
  Serial.print("read adc 1: ");
  Serial.print(v);
  Serial.print(", volts: ");
  Serial.println(adc.sixteenBitToVolts(v));
  delay(500);

  dac.setDACChannel(1, -4);
  delay(10);
  v = adc.setAndReadADC(0);
  Serial.print("read adc 0: ");
  Serial.print(v);
  Serial.print(", volts: ");
  Serial.println(adc.sixteenBitToVolts(v));

  v = adc.setAndReadADC(1);
  Serial.print("read adc 1: ");
  Serial.print(v);
  Serial.print(", volts: ");
  Serial.println(adc.sixteenBitToVolts(v));

  // delay(500);
  // dac.setDACChannel(0, -0.8*dac.v_ref);
  // dac.setDACChannel(1, -0.8*dac.v_ref);
  // delay(10);

  // v = adc.readADC();
  // Serial.print("read adc: ");
  // Serial.println(v);
}

void setupChips() {
  // initialises the DAC for SPI communication
  pinMode(CS_ADC, OUTPUT);  // need to set our CS pins to output
  pinMode(ADC_RST, OUTPUT);

  pinMode(CS_DAC, OUTPUT);
  pinMode(LDAC, OUTPUT);
  pinMode(DAC_ENABLE, OUTPUT);

  SPI.begin();                 // setup SPI (set pins to in/out etc)
  digitalWrite(CS_ADC, HIGH);  // CS pins need to start high
  digitalWrite(CS_DAC, HIGH);

  dac.init();  // initialise DAC's internal reference register
  digitalWrite(LDAC, LOW);

  adc.init();
}
