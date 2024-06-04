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

const float V_MAX = 0.5;  // max voltage to apply
const float V_MIN = -0.5;
const float OFFSET = 0.0;      // max voltage to apply
const uint16_t N_STEPS = 200;  // number of steps in scan
const float V_STEP = (V_MAX - V_MIN) / float(N_STEPS);  // voltage step
const float WINDOW_FRAC = 0.5;
const float MAX_BIGGEST_DIFF = 10;
const float MIN_BIGGEST_DIFF = 0.05;
const uint16_t V_LOW_THRESHOLD = adc.voltsToMu(1.1);
const uint16_t V_LOCK_THRESHOLD = adc.voltsToMu(0.4);
const bool sweep_mode = false;

bool AUTO_LOCK = false;
// int AUTO_LOCK = 0

float biggest_diff = 0.0;
uint16_t ind_biggest_diff = N_STEPS;
uint16_t v_low = adc.voltsToMu(1.185);
uint16_t read_voltages[N_STEPS] = {0};
uint16_t set_point = 0;
uint16_t v_IJD;
float set_voltage = V_MIN;
double diff;
uint16_t rise_voltage;
float set_v_biggest_diff;
float set_v_rise_voltage;
int state = 0;
int last_state = 0;

void setup() {
  Serial.begin(9600);
  setupChips();

  adc.setChannelRange(1, 0);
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

    case 5:
      resetOutputs();
      break;

    default:
      delay(50);
      break;
  }
  last_state = state;
  // delay(100);
}

inline double getSetV(int i) { return V_MAX - (i * V_STEP) + OFFSET; }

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
  resetOutputs();

  adc.init();
}

void resetOutputs() {
  for (uint8_t i = 0; i <= 3; i++) {
    dac.setDACChannel(i, 0.0);
  }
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

  dac.sweepDown(DAC_CH, set_voltage, V_MIN, V_STEP, 0);
  dac.sweepDAC(DAC_CH, V_MIN, V_MAX, V_STEP,
               0);  // sweep the dac from the last set point to the max voltage
  biggest_diff =
      0.0;  // have to reset this varelocklue for the if statement later

  for (uint16_t i = 0; i < N_STEPS; i++) {
    dac.setDACChannel(DAC_CH, getSetV(i));  // start high and go down
    v_IJD = adc.readADCMu();
    // Serial.print("read voltage: ");
    // Serial.println(adc.muToVolts(v_IJD));
    dac.setDACChannel(1, adc.muToVolts(v_IJD));  // val
    read_voltages[i] = v_IJD;

    if ((v_IJD > V_LOW_THRESHOLD) &&
        (i > 0))  // find the sharp rise window edge
    {
      diff = adc.muToVolts(v_IJD) -
             adc.muToVolts(read_voltages[i - 1]);  // compare each value with
      // previous to find the sharp rise
      // Serial.print("voltage diff: ");
      // Serial.println(diff);
      if ((diff > biggest_diff) &&  // (diff > MIN_BIGGEST_DIFF) &&
          (diff < MAX_BIGGEST_DIFF)) {
        biggest_diff = diff;
        ind_biggest_diff = i - 1;
        set_v_biggest_diff = getSetV(ind_biggest_diff);
        v_low = read_voltages[ind_biggest_diff];
        Serial.print("new biggest diff: ");
        Serial.println(biggest_diff);
      }
    }
  }

  for (uint16_t i = ind_biggest_diff; i > 0;
       i--)  // find the slow rise window edge
  {  // i can do this inside the other loop if i can assume that vLow doesn't
     // change significantly between runs.
    if (read_voltages[i] >
        v_low + 0.1 * biggest_diff)  // look for where the voltage gets 10%
                                     // of the way to the max value
    {
      rise_voltage = read_voltages[i];
      set_v_rise_voltage = getSetV(i);
      set_point = uint16_t(i + (ind_biggest_diff - i) * WINDOW_FRAC);
      set_voltage = getSetV(set_point);
      dac.setDACChannel(DAC_CH, set_voltage);
      break;
    }
  }
  Serial.print("biggest_diff: ");
  printMuAndVolts(biggest_diff);
  Serial.print("at set voltage: ");
  Serial.println(set_v_biggest_diff);
  Serial.print("v_low: ");
  printMuAndVolts(v_low);
  Serial.print("rise_point: ");
  printMuAndVolts(rise_voltage);
  Serial.print("at set voltage: ");
  Serial.println(set_v_rise_voltage);
  Serial.print("set_voltage: ");
  Serial.println(set_voltage);
  state = 0;
  last_state = 0;
}

void printMuAndVolts(int mu) {
  Serial.print(mu);
  Serial.print(" mu; ");
  Serial.print(adc.muToVolts(mu));
  Serial.println(" V");
}

void sweep() {
  dac.sweepDAC(DAC_CH, V_MIN, V_MAX, V_STEP, 0);
  dac.sweepDown(DAC_CH, V_MAX, V_MIN, V_STEP, 0);
}

void testLoop() {
  adc.setADCChannel(0);
  delay(500);
  dac.setDACChannel(DAC_CH, 4.0);
  delay(10);

  adc.readAndPrint(0);

  adc.readAndPrint(1);
  delay(500);

  dac.setDACChannel(DAC_CH, 1.0);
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