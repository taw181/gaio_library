#include <ADS8684.h>
#include <DAC8564.h>
#include <SPI.h>

#include "CommandHandler.h"

struct LockSettings
{
  float v_max; // max voltage to apply
  float v_min;
  uint16_t n_steps; // number of steps in scan
  float window_frac;
  float min_diff;
  float v_low_threshold;
  float v_rise_threshold;
  float v_lock;
  bool auto_relock;
};

class relocker
{
public:
  uint8_t dac_ch;
  uint8_t adc_ch;
  DAC8564 dac;
  ADS8684 adc;

  relocker(uint8_t dac_ch, uint8_t adc_ch, DAC8564 dac, ADS8684 adc)
      : dac_ch(dac_ch), adc_ch(adc_ch), dac(dac), adc(adc) {};

  void init() {};

  // defaults //
  LockSettings settings = {0.8, -0.8, 100, 0.5, 0.05, 1.1, 0.0, false};

  inline float getSetV(uint16_t i, float v_max, float v_step)
  {
    return v_max - (i * v_step);
  };

  void run()
  {
    if (settings.auto_relock)
    {
      auto_relock();
    };
  }

  void auto_relock()
  {
    if (adc.readADC() < settings.v_low_threshold)
    { // after setting, check
      // the injection worked
      relock();
    };
  }

  void relock()
  {
    float v_step = (settings.v_max - settings.v_min) /
                   float(settings.n_steps); // voltage step
    uint16_t ind_biggest_diff = settings.n_steps;
    int16_t v_read;
    int16_t diff;
    int16_t read_voltages[settings.n_steps] = {};
    uint16_t set_voltages_mu[settings.n_steps];
    for (uint32_t i = 0; i < settings.n_steps; i++)
    {
      set_voltages_mu[i] = dac.voltsToMu(getSetV(i, settings.v_max, v_step));
    }
    Serial.println(settings.v_low_threshold);
    uint16_t mu_low_threshold = adc.voltsToMu(settings.v_low_threshold);

    bool relocking = true;

    while (relocking)
    {
      // reset everything at the start of the loop
      int16_t biggest_diff = adc.voltsToMu(settings.min_diff);
      bool found_rise = false;
      uint16_t rise_index = 0;
      int16_t v_low = adc.MAX_BITS;

      adc.setADCChannel(adc_ch);

      // sweep max to min then back up again to deal with the hysteresis
      for (uint32_t i = 0; i < settings.n_steps; i++)
      {
        dac.setDACChannelMu(dac_ch, set_voltages_mu[i]);
      } // start high and go down
      for (uint32_t i = 1; i <= settings.n_steps; i++)
      {
        dac.setDACChannelMu(dac_ch, set_voltages_mu[settings.n_steps - i]);
      };

      // step the voltage and record adc value. we also look for the large
      // step in read voltage inside this loop
      for (uint32_t i = 0; i < settings.n_steps; i++)
      {
        dac.setDACChannelMu(dac_ch,
                            set_voltages_mu[i]); // start high and go down
        delayMicroseconds(
            20); // brief delay to make sure the controller/diode can keep up
        v_read = adc.readADCMu();
        read_voltages[i] = v_read;
        v_low = (v_read < v_low)
                    ? v_read
                    : v_low; // keep track of the lowest value recorded

        if ((uint16_t(v_read) >
             mu_low_threshold) && // only bother checking for the
                                  // step if above a threshold
            (i > 0))              // don't look on the first step
        {
          diff = v_read -
                 read_voltages[i - 1]; // compare each value with previous
          if (diff > biggest_diff)
          {
            biggest_diff = diff; // keep track of the largest voltage
                                 // difference seen between steps
            ind_biggest_diff = i - 1;
          }
        }
      }

      for (uint16_t i = ind_biggest_diff - 5; i > 0;
           i--) // find the slow rise window edge. don't need to look near
                // the sharp rise
      {
        if (read_voltages[i] >
            int16_t(adc.voltsToMu(settings.v_rise_threshold))) // look for where the voltage gets
                                                               // 20% of the way to the max value

        {
          found_rise = true;
          rise_index = i;
          break; // once we've passed the threshold we can stop looking
        }
      }
      if (found_rise)
      {
        Serial.println("found rise");
        settings.v_lock = getSetV(
            rise_index + (ind_biggest_diff - rise_index) *
                             settings.window_frac,
            settings.v_max, v_step); // calculate the
        //     set voltage from the indeces
        //               // of the sharp and slow voltage rises
        uint16_t i_lock =
            rise_index + (ind_biggest_diff - rise_index) * settings.window_frac;
        dac.setDACChannel(dac_ch, settings.v_lock);
        for (uint16_t i = 1; i <= settings.n_steps; i++)
        {
          dac.setDACChannelMu(dac_ch, set_voltages_mu[settings.n_steps - i]);
        };
        for (uint16_t i = 0; i <= i_lock; i++)
        {
          dac.setDACChannelMu(dac_ch, set_voltages_mu[i]);
          delayMicroseconds(20);
        };
        // dac.sweepDAC(dac_ch, settings.v_max, settings.v_lock, v_step, 0);
        if (adc.readADCMu() < mu_low_threshold)
        { // after setting, check
          // the injection worked
          relocking = false;
        }
        else
        {
          Serial.println(adc.readADC());
          Serial.println(settings.v_low_threshold);
        }
      }

      if (readSerial() == 1)
      {
        dac.setDACChannel(dac_ch, 0); // user can turn off the autolock by
                                      // sending a 1 via serial
        return;
      }
    }
  };

  void calibrate()
  {
    // do a scan without reclocking to set sensible thresholds
    float v_read;
    adc.setADCChannel(adc_ch);
    float v_step = (settings.v_max - settings.v_min) /
                   float(settings.n_steps); // voltage step

    float biggest = adc.range_low;
    float smallest = adc.range_high;
    float last_voltage = adc.muToVolts(adc.MAX_BITS);
    float min_diff;

    dac.sweepDAC(dac_ch, settings.v_min, settings.v_max, v_step, 100);

    for (uint16_t i = 0; i < settings.n_steps; i++)
    {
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
    dac.setDACChannel(dac_ch, settings.v_lock);
    // settings.min_diff = (biggest - smallest) / 5.0;
    settings.v_low_threshold = smallest * 1.05;
    settings.v_rise_threshold = smallest + 0.008;
    Serial.print("biggest: ");
    Serial.println(biggest);
    Serial.print("smallest: ");
    Serial.println(smallest);
    Serial.print("min_diff: ");
    Serial.println(settings.min_diff);
    Serial.print("v_low_threshold: ");
    Serial.println(settings.v_low_threshold);
    Serial.print("v_rise_threshold: ");
    Serial.println(settings.v_rise_threshold);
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

  void printSettings()
  {
    Serial.print("v_max: ");
    Serial.println(settings.v_max);
    Serial.print("v_min: ");
    Serial.println(settings.v_min);
    Serial.print("n_steps: ");
    Serial.println(settings.n_steps);
    Serial.print("window_frac: ");
    Serial.println(settings.window_frac);
    Serial.print("min_diff: ");
    Serial.println(settings.min_diff);
    Serial.print("v_low_threshold: ");
    Serial.println(settings.v_low_threshold);
    Serial.print("v_lock: ");
    Serial.println(settings.v_lock);
  }
  int readSerial()
  {
    // Serial.print("checking for state... ");
    if (Serial.available() > 0)
    {
      return Serial.parseInt();
    }
    else
    {
      return 0;
    }
  }
};
