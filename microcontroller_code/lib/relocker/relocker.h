#include <ADS8684.h>
#include <DAC8564.h>
#include <SPI.h>

#include "CommandHandler.h"

struct LockSettings {
  double v_max;  // max voltage to apply
  double v_min;
  uint16_t n_steps;  // number of steps in scan
  double window_frac;
  double min_diff;
  double v_low_threshold;
  double v_lock;
  bool auto_relock;
};

class relocker {
 public:
  uint8_t dac_ch;
  uint8_t adc_ch;
  DAC8564 dac;
  ADS8684 adc;

  relocker(uint8_t dac_ch, uint8_t adc_ch, DAC8564 dac, ADS8684 adc)
      : dac_ch(dac_ch), adc_ch(adc_ch), dac(dac), adc(adc) {};

  void init() {};

  // defaults //
  LockSettings settings = {0.8, -0.8, 100, 0.5, 0.05, 1.1};

  inline double getSetV(uint16_t i, double v_max, double v_step) {
    return v_max - (i * v_step);
  };

  void run() {
    if (settings.auto_relock) {
      auto_relock();
    };
  }

  void auto_relock() {
    if (adc.readADC() < settings.v_low_threshold) {  // after setting, check
                                                     // the injection worked
      relock();
    };
  }

  void relock() {
    double v_step = (settings.v_max - settings.v_min) /
                    double(settings.n_steps);  // voltage step
    uint16_t ind_biggest_diff = settings.n_steps;
    float v_read;
    double diff;
    float read_voltages[settings.n_steps] = {};

    bool relocking = true;

    while (relocking) {
      // reset everything at the start of the loop
      double biggest_diff = settings.min_diff;
      bool found_rise = false;
      uint16_t rise_index = 0;
      float v_low = adc.muToVolts(adc.MAX_BITS);

      adc.setADCChannel(adc_ch);

      // sweep max to min then back up again to deal with the hysteresis
      dac.sweepDAC(dac_ch, settings.v_max, settings.v_min, v_step, 0);
      dac.sweepDAC(dac_ch, settings.v_min, settings.v_max, v_step, 0);

      // step the voltage and record adc value. we also look for the large step
      // in read voltage inside this loop
      for (uint16_t i = 0; i < settings.n_steps; i++) {
        dac.setDACChannel(dac_ch, getSetV(i, settings.v_max,
                                          v_step));  // start high and go down
        v_read = adc.readADC();
        read_voltages[i] = v_read;
        v_low = (v_read < v_low)
                    ? v_read
                    : v_low;  // keep track of the lowest value recorded

        if ((v_read >
             settings.v_low_threshold) &&  // only bother checking for the step
                                           // if above a threshold
            (i > 0))                       // don't look on the first step
        {
          diff = v_read -
                 read_voltages[i - 1];  // compare each value with previous
          if (diff > biggest_diff) {
            biggest_diff = diff;       // keep track of the largest voltage
                                       // difference seen between steps
            ind_biggest_diff = i - 1;  // whether we say the jump happens on the
                                       // high side or low side isn't important,
                                       // low side used here
          }
        }
        delayMicroseconds(100);
      }

      for (uint16_t i = ind_biggest_diff - 5; i > 0;
           i--)  // find the slow rise window edge. don't need to look near the
                 // sharp rise
      {
        if (read_voltages[i] >
            v_low + 0.2 * biggest_diff)  // look for where the voltage gets X%
                                         // of the way to the max value

        {
          found_rise = true;
          rise_index = i;
          break;  // once we've passed the threshold we can stop looking
        }
      }
      if (found_rise) {
        settings.v_lock = getSetV(
            rise_index + (ind_biggest_diff - rise_index) * settings.window_frac,
            settings.v_max,
            v_step);  // calculate the set voltage from the indeces of the sharp
                      // and slow voltage rises
        dac.sweepDAC(dac_ch, settings.v_min, settings.v_max, v_step,
                     0);  // sweep up and down for hystersis
        dac.sweepDAC(dac_ch, settings.v_max, settings.v_lock, v_step, 0);
        if (adc.readADC() < settings.v_low_threshold) {  // after setting, check
                                                         // the injection worked
          relocking = false;
        }
      }

      if (readSerial() ==
          1) {  // user can turn off the autolock by sending a 1 via serial
        return;
      }
    }
  };

  void calibrate(const ParameterLookup& params) {
    // do a scan without reclocking to find lowest and highest values to get
    // sensible thresholds
    uint8_t dac_ch = atoi(params[1]);
    float v_read;
    uint8_t n_steps = 20;
    adc.setADCChannel(atoi(params[2]));
    double v_step =
        (settings.v_max - settings.v_min) / double(n_steps);  // voltage step

    float biggest = adc.range_low;
    float smallest = adc.range_high;
    float last_voltage = adc.muToVolts(adc.MAX_BITS);
    float min_diff;

    dac.sweepDAC(0, settings.v_min, settings.v_max, v_step, 100);

    for (uint16_t i = 0; i < n_steps; i++) {
      dac.setDACChannel(dac_ch, getSetV(i, settings.v_max, v_step));
      v_read = adc.readADC();
      biggest = (v_read > biggest) ? v_read : biggest;
      smallest = (v_read < smallest) ? v_read : smallest;
      min_diff = (v_read - last_voltage) / 2;
      settings.min_diff =
          (min_diff > settings.min_diff) ? min_diff : settings.min_diff;
      last_voltage = v_read;
      delayMicroseconds(100);
    }
    // settings.min_diff = (biggest - smallest) / 5.0;
    settings.v_low_threshold = smallest + settings.min_diff * 0.3;
    Serial.print("biggest: ");
    Serial.println(biggest);
    Serial.print("smallest: ");
    Serial.println(smallest);
    Serial.print("min_diff: ");
    Serial.println(settings.min_diff);
    Serial.print("v_low_threshold: ");
    Serial.println(settings.v_low_threshold);
  }

  void sweep(const ParameterLookup& params) {
    uint8_t dac_ch = atoi(params[1]);
    double v_min = atof(params[2]);
    double v_max = atof(params[3]);
    double v_step = atof(params[4]);
    uint32_t freq = atoi(params[5]);
    uint32_t n_steps = uint32_t((v_max - v_min) / v_step);
    int32_t delay_0 = int32_t(1000000 / (freq * n_steps * 2)) - 91;
    uint32_t delay = (delay_0 > 0) ? delay_0 : 0;
    bool sweeping = true;

    while (sweeping) {
      dac.sweepDAC(dac_ch, v_min, v_max, v_step, delay);
      dac.sweepDAC(dac_ch, v_max, v_min, v_step, delay);
      if (readSerial() == 1) {  // user can stop the sweeping by sending a 1.
                                // only checks every 10 ramps
        sweeping = false;
        dac.setDACChannel(dac_ch, 0.0);
        return;
      }
    }
  }

  //     void setScanSettings(const ParameterLookup& params) {
  //     settings.v_max = atof(params[1]);
  //     settings.v_min = atof(params[2]);
  //     settings.n_steps = atoi(params[3]);
  //   }

  //   void setLockSettings(const ParameterLookup& params) {
  //     settings.window_frac = atof(params[1]);
  //     settings.min_diff = atof(params[2]);
  //     settings.v_low_threshold = atof(params[3]);
  //   }

  //   void printSettings() {
  //     Serial.print("v_max: ");
  //     Serial.println(settings.v_max);
  //     Serial.print("v_min: ");
  //     Serial.println(settings.v_min);
  //     Serial.print("n_steps: ");
  //     Serial.println(settings.n_steps);
  //     Serial.print("window_frac: ");
  //     Serial.println(settings.window_frac);
  //     Serial.print("min_diff: ");
  //     Serial.println(settings.min_diff);
  //     Serial.print("v_low_threshold: ");
  //     Serial.println(settings.v_low_threshold);
  //     Serial.print("v_lock: ");
  //     Serial.println(settings.v_lock);
  //   }
};

int readSerial() {
  // Serial.print("checking for state... ");
  if (Serial.available() > 0) {
    return Serial.parseInt();
  } else {
    return 0;
  }
}
