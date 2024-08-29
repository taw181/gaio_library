#include "Arduino.h"
#include <ADS8684.h>
#include <DAC8564.h>
#include <SPI.h>
#include <OSFS.h>
#include <stdlib.h>
#include <stdio.h>

#include "CommandHandler.h"

// Useful consts
const OSFS::result NOERR = OSFS::result::NO_ERROR;
const OSFS::result NOTFOUND = OSFS::result::FILE_NOT_FOUND;

uint16_t OSFS::startOfEEPROM = 1;
uint16_t OSFS::endOfEEPROM = 1024;

void OSFS::readNBytes(uint16_t address, unsigned int num, byte *output)
{
  for (uint16_t i = address; i < address + num; i++)
  {
    *output = EEPROM.read(i);
    output++;
  }
}
void OSFS::writeNBytes(uint16_t address, unsigned int num, const byte *input)
{
  for (uint16_t i = address; i < address + num; i++)
  {
    EEPROM.update(i, *input);
    input++;
  }
}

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
  float wait_time;
};

class Relocker
{
public:
  const uint8_t DAC_CH;
  const uint8_t ADC_CH;
  DAC8564 dac;
  ADS8684 adc;
  LockSettings settings;
  OSFS::result r;
  char file_name[5];

  // Relocker(const Relocker &obj) = delete;

  Relocker(uint8_t dac_ch, uint8_t adc_ch, DAC8564 dac, ADS8684 adc)
      : DAC_CH(dac_ch), ADC_CH(adc_ch), dac(dac), adc(adc)
  {
    itoa(DAC_CH, file_name, 10);
    r = OSFS::getFile(file_name, settings);
    if (r == OSFS::result::UNFORMATTED)
    {
      OSFS::format();
      defaultSettings();
    };
    if (r == NOTFOUND)
    {
      defaultSettings();
    }
  };

  void init() {};

  void defaultSettings()
  {
    settings = {1, -1, 100, 0.5, 0.3, 1.1, 0.03, 0.0, false, 1000};
    OSFS::newFile(file_name, settings, true);
  }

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
    uint16_t v_read;
    int32_t diff;
    uint16_t read_voltages[settings.n_steps] = {};
    uint16_t set_voltages_mu[settings.n_steps];
    for (uint16_t i = 0; i < settings.n_steps; i++)
    {
      set_voltages_mu[i] = dac.voltsToMu(getSetV(i, settings.v_max, v_step));
    }
    uint16_t mu_low_threshold = adc.voltsToMu(settings.v_low_threshold);
    uint16_t mu_rise_threshold = adc.voltsDiffToMu(settings.v_rise_threshold);

    bool relocking = true;

    while (relocking)
    {
      // reset everything at the start of the loop
      int32_t biggest_diff = int16_t(adc.voltsToMu(settings.min_diff));
      bool found_rise = false;
      uint16_t rise_index = 0;
      uint16_t v_low = adc.MAX_BITS;

      adc.setADCChannel(ADC_CH);

      // sweep max to min then back up again to deal with the hysteresis
      // for (uint32_t i = 0; i < settings.n_steps; i++)
      // {
      //   dac.setDACChannelMu(DAC_CH, set_voltages_mu[i]);
      // } // start high and go down
      // for (uint32_t i = 1; i <= settings.n_steps; i++)
      // {
      //   dac.setDACChannelMu(DAC_CH, set_voltages_mu[settings.n_steps - i]);
      // };

      dac.setDACChannelMu(DAC_CH, set_voltages_mu[0]);
      delayMicroseconds(settings.wait_time);

      // step the voltage and record adc value. we also look for the large
      // step in read voltage inside this loop
      for (uint32_t i = 0; i < settings.n_steps; i++)
      {
        dac.setDACChannelMu(DAC_CH,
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
          diff = int16_t(v_read -
                         read_voltages[i - 1]); // compare each value with previous
          if (diff > biggest_diff)
          {
            biggest_diff = diff; // keep track of the largest voltage
                                 // difference seen between steps
            ind_biggest_diff = i - 1;
          }
        }
      }

      for (uint16_t i = ind_biggest_diff - 2; i > 0;
           i--) // find the slow rise window edge. don't need to look near
                // the sharp rise
      {
        if (read_voltages[i] >
            v_low + mu_rise_threshold) // look for where the voltage rise above a threshold

        {
          found_rise = true;
          rise_index = i;
          break; // once we've passed the threshold we can stop looking
        }
      }
      if (found_rise)
      {
        Serial.println("lock");
        uint16_t i_lock =
            rise_index + (ind_biggest_diff - rise_index) * settings.window_frac;
        settings.v_lock = getSetV(
            i_lock,
            settings.v_max, v_step); // calculate the
        //     set voltage from the indeces
        //               // of the sharp and slow voltage rises
        // dac.setDACChannel(DAC_CH, settings.v_lock);
        // for (uint16_t i = 1; i <= settings.n_steps; i++)
        // {
        //   dac.setDACChannelMu(DAC_CH, set_voltages_mu[settings.n_steps - i]);
        // };
        dac.setDACChannel(DAC_CH, settings.v_max);
        delayMicroseconds(settings.wait_time);
        dac.setDACChannel(DAC_CH, settings.v_lock);
        delayMicroseconds(settings.wait_time);
        // dac.sweepDAC(DAC_CH, settings.v_max, settings.v_lock, v_step, 0);
        if (adc.readADCMu() < mu_low_threshold)
        { // after setting, check
          // the injection workdac.voltsToMu(v_step) - dac.voltsToMu(0)cked");
          relocking = false;
          for (uint16_t i = 0; i < settings.n_steps; i++)
          {
            Serial.print(adc.muToVolts(read_voltages[i]));
            Serial.print(", ");
          }
          Serial.println(" ");
          for (uint16_t i = 0; i < settings.n_steps; i++)
          {
            Serial.print(read_voltages[i]);
            Serial.print(", ");
          }
          Serial.println(" ");
          Serial.print("lock index: ");
          Serial.println(i_lock);
          Serial.print("lock voltage: ");
          Serial.println(settings.v_lock);
          Serial.print("read voltage at lock point: ");
          Serial.println(adc.voltsToMu(read_voltages[i_lock]));
          Serial.print("rise index: ");
          Serial.println(rise_index);
        }
        // else
        // {
        //   Serial.println("not locked");
        //   Serial.print("reading: ");
        //   Serial.println(adc.readADC());
        //   Serial.print("threshold: ");
        //   Serial.println(adc.muToVolts(mu_low_threshold));
        //   Serial.print("set voltage: ");
        //   Serial.println(settings.v_lock);
        // }
      }

      if (readSerial() == 1)
      {
        dac.setDACChannel(DAC_CH, 0); // user can turn off the autolock by
                                      // sending a 1 via serial
        return;
      }
    }
  };

  void calibrate()
  {
    // do a scan without reclocking to set sensible thresholds
    float v_read;
    adc.setADCChannel(ADC_CH);
    float v_step = (settings.v_max - settings.v_min) /
                   float(settings.n_steps); // voltage step

    float biggest = adc.range_low;
    float smallest = adc.range_high;
    float last_voltage = adc.muToVolts(adc.MAX_BITS);
    float min_diff;

    dac.sweepDAC(DAC_CH, settings.v_min, settings.v_max, v_step, 100);

    for (uint16_t i = 0; i < settings.n_steps; i++)
    {
      dac.setDACChannel(DAC_CH, getSetV(i, settings.v_max, v_step));
      v_read = adc.readADC();
      biggest = (v_read > biggest) ? v_read : biggest;
      smallest = (v_read < smallest) ? v_read : smallest;
      min_diff = (v_read - last_voltage) / 2;
      settings.min_diff =
          (min_diff > settings.min_diff) ? min_diff : settings.min_diff;
      last_voltage = v_read;
      delayMicroseconds(100);
    }
    dac.setDACChannel(DAC_CH, settings.v_lock);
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
    Serial.print("wait_time: ");
    Serial.println(settings.wait_time);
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

  void updateSettings() { OSFS::newFile(file_name, settings, true); }

  OSFS::result clearSettings() { return OSFS::deleteFile(file_name); }
};

class Watcher
{
public:
  uint8_t adc_ch;
  ADS8684 adc;
  const uint16_t THRESHOLD = adc.voltsToMu(2.5);

  Watcher(uint8_t adc_ch, ADS8684 adc)
      : adc_ch(adc_ch), adc(adc) {
        };

  bool check()
  {
    return adc.setAndReadADCMu(adc_ch) > THRESHOLD;
  };
};