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

const int DAC_CH = 0;

const uint16_t V_MAX = dac.voltsToMu(1.0);            // max voltage to apply
const uint16_t V_MIN = dac.voltsToMu(-1.0);           // max voltage to apply
const uint16_t N_STEPS = 200;                         // number of steps in scan
const uint16_t V_STEP = (V_MAX - V_MIN) / (N_STEPS);  // voltage step
const float WINDOW_FRAC = 0.5;
const uint16_t MAX_BIGGEST_DIFF = 60000;
const uint16_t MIN_BIGGEST_DIFF = adc.voltsToMu(0.05);
const uint16_t V_LOW_THRESHOLD = adc.voltsToMu(0.4);
const uint16_t V_LOCK_THRESHOLD = adc.voltsToMu(0.4);
const bool sweep_mode = false;

bool AUTO_LOCK = false;
// int AUTO_LOCK = 0

uint16_t biggest_diff = adc.voltsToMu(0.0);
uint16_t ind_biggest_diff = N_STEPS;
uint16_t v_low = adc.voltsToMu(1.185);
uint16_t read_voltages[N_STEPS] = {adc.voltsToMu(0.0)};
uint16_t set_point = 0;
uint16_t read_IJD;
uint16_t v_IJD;
uint16_t set_voltage = V_MIN;
uint16_t diff;
uint16_t rise_min;
uint16_t rise_max;
uint16_t rise_voltage;
uint16_t set_v_biggest_diff;
uint16_t set_v_rise_voltage;
int state = 0;
int last_state = 0;

void setup() {
  Serial.begin(9600);
  setupChips();

  adc.setADCChannel(1);
}

void loop() {
  // put your main code here, to run repeatedly:

  state = checkState();
  // Serial.print("current state: ");
  // Serial.println(state);
  switch (state)

  {
    case 0:
      delay(50);
      break;

    case 1:
      relock();
      break;

    case 2:

      sweep();
      break;

    case 3:
      testLoop();
      break;

    case 4:
      readAndWrite();
      break;

    default:
      delay(50);
      break;
  }
  last_state = state;
  // delay(100);
}

inline uint16_t getSetV(int i) { return V_MAX - (i * V_STEP); }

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
  dac.setDACChannel(0, 0.0);
  dac.setDACChannel(1, 0.0);

  adc.init();
}

int checkState() {
  // Serial.print("checking for state... ");
  if (Serial.available() > 0) {
    int new_state = Serial.parseInt();
    // Serial.println(new_state);
    return new_state;
  } else {
    // Serial.println("none");
    return last_state;
  }
}

void relock() {
  adc.setADCChannel(0);

  dac.sweepDownMu(DAC_CH, set_voltage, V_MIN, V_STEP, 0);
  dac.sweepDACMu(
      DAC_CH, V_MIN, V_MAX, V_STEP,
      0);  // sweep the dac from the last set point to the max voltage
  biggest_diff = adc.voltsToMu(
      0.0);  // have to reset this value for the if statement later

  for (uint16_t i = 0; i < N_STEPS; i++) {
    dac.setDACChannel(DAC_CH, getSetV(i));  // start high and go down
    v_IJD = adc.readADCMu();
    dac.setDACChannel(1, v_IJD);  // val
    read_voltages[i] = v_IJD;

    if ((v_IJD > V_LOW_THRESHOLD) &&
        (i > 0))  // find the sharp rise window edge
    {
      diff = v_IJD - read_voltages[i - 1];  // compare each value with
                                            // previous to find the sharp rise
      Serial.println(diff);
      if ((diff > biggest_diff) && (diff > MIN_BIGGEST_DIFF) &&
          (diff < MAX_BIGGEST_DIFF)) {
        biggest_diff = diff;
        ind_biggest_diff = i - 1;
        set_v_biggest_diff = getSetV(ind_biggest_diff);
        v_low = read_voltages[ind_biggest_diff];
      }
    }
    // delayMicroseconds(100)
  }
  // rise_min = v_low + 0.1 * biggest_diff;
  rise_min = v_low + adc.voltsToMu(0.1 * adc.muToVolts(biggest_diff));

  for (uint16_t i = ind_biggest_diff; i > 0;
       i--)  // find the slow rise window edge
  {  // i can do this inside the other loop if i can assume that vLow doesn't
     // change significantly between runs.
    if (read_voltages[i] > rise_min)  // look for where the voltage gets 10%
                                      // of the way to the max value
    {
      rise_voltage = read_voltages[i];
      set_v_rise_voltage = getSetV(i);
      set_point = uint16_t(i + (ind_biggest_diff - i) * WINDOW_FRAC);
      set_voltage = V_MAX - set_point * V_STEP;
      dac.setDACChannel(DAC_CH, set_voltage);
      break;
    }
  }
  Serial.print("biggest_diff: ");
  Serial.println(adc.muToVolts(biggest_diff));
  Serial.print("at set voltage: ");
  Serial.println(dac.muToVolts(set_v_biggest_diff));
  Serial.print("v_low: ");
  Serial.println(adc.muToVolts(v_low));
  Serial.print("rise_point: ");
  Serial.println(adc.muToVolts(rise_voltage));
  Serial.print("at set voltage: ");
  Serial.println(dac.muToVolts(set_v_rise_voltage));
  Serial.print("set_voltage: ");
  Serial.println(dac.muToVolts(set_voltage));
  state = 0;
  last_state = 0;
}

void sweep() {
  dac.sweepDACMu(DAC_CH, V_MIN, V_MAX, V_STEP, 0);
  dac.sweepDownMu(DAC_CH, V_MAX, V_MIN, V_STEP, 0);
}

void testLoop() {
  adc.setADCChannel(0);
  delay(500);
  dac.setDACChannel(DAC_CH, 4.0);
  delay(10);

  adc.readAndPrint(0);

  adc.readAndPrint(1);
  delay(500);

  dac.setDACChannel(DAC_CH, -4.0);
  delay(10);
  adc.readAndPrint(0);

  adc.readAndPrint(1);
}

void readAndWrite() {
  adc.setADCChannel(1);
  for (int i = 0; i < 10000; i++) {
    uint16_t v = adc.readADCMu();
    dac.setDACChannel(1, v);
  }
}