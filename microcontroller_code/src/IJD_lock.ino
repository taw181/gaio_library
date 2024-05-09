#include <DAC8564.h>
#include <SPI.h>

// const int MOSI = 11; // spi pins automatically chosen by built-in SPI module
// const int MISO = 12; // needed if using custom SPI module
// const int SCLK = 13;

const int CS_ADC = 2;  // chip select / sync pin out channel for ADC
const int ADC_RST = 7;

const int CS_DAC = 8;  // chip select / sync pin out channel for DAC8-16
const int LDAC = 9;    //
const int DAC_ENABLE = 14;
const float ADC_REF = 4.096;
DAC8564 dac(CS_DAC, LDAC, DAC_ENABLE, false, ADC_REF);

// int pin_state = 0;
// int last_pin_state = 0;

// const int VOLT = 32776;           // 1V for 16 bit 0-5V range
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
  // dac.powerDownChannel(0, 0);
  delay(10);
  dac.setDACChannel(0, 1.0);
  dac.setDACChannel(1, 0.1);
  dac.setDACChannel(2, 0.2);
  dac.setDACChannel(3, 0.3);
}
void loop() {
  dac.setDACChannel(2, 0.0);
  delayMicroseconds(500);
  dac.setDACChannel(2, 0.0);
  // Serial.print("set value 1V: ");
  // Serial.println(dac.voltsTo16Bit(1.0));
  // delay(500);
  // Serial.print("set value 0.1V: ");
  // Serial.println(dac.voltsTo16Bit(0.1));
  // delay(500);
  // Serial.print("set value 0.2V: ");
  // Serial.println(dac.voltsTo16Bit(0.2));
  // delay(500);
  // Serial.print("set value 0.3V: ");
  // Serial.println(dac.voltsTo16Bit(0.3));
  // delay(500);
  // delay(10);
  // dac.setDACChannel(0, 1.0);
  // dac.setDACChannel(1, 4.0);
  // dac.setDACChannel(2, 2.0);
  // dac.setDACChannel(3, 0.5);
  // delay(500);
  // dac.setDACChannel(0, 0.0);
  // dac.setDACChannel(1, 0.0);
  // dac.setDACChannel(2, 0.0);
  // dac.setDACChannel(3, 0.0);

  // delay(500);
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
}
