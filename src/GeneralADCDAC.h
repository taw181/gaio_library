#include <ADS8684.h>
#include <DAC8564.h>
#include <SPI.h>

namespace GeneralADCDAC
{
    constexpr uint8_t CS_ADC = 2; // chip select / sync pin out channel for ADC
    constexpr uint8_t ADC_RST = 7;

    constexpr uint8_t CS_DAC = 8; // chip select / sync pin out channel for DAC
    constexpr uint8_t LDAC = 9;   //
    constexpr uint8_t DAC_ENABLE = 10;

    constexpr float DAC_MAX_VOLTAGE = 2.0; // maximum output voltage of the DAC
    constexpr float DAC_MIN_VOLTAGE = 0.0; // minimum output voltage of the DAC

    constexpr float OUTPUT_MAX_VOLTAGE = 4.0;  // maximum output voltage of the opamps
    constexpr float OUTPUT_MIN_VOLTAGE = -4.0; // minimum output voltage of the opamps

    const SPISettings SPI_SETTINGS(
        50000000, MSBFIRST,
        SPI_MODE2); // settings to pass to SPI.beginTransaction

    ADS8684 adc(CS_ADC, ADC_RST, SPI_SETTINGS);
    DAC8564 dac(CS_DAC, DAC_ENABLE, LDAC, false, adc.VINTREF, SPI_SETTINGS);
}

// Initiate the hardware
void setupChips()
{
    SPI.begin();                               // setup SPI (set pins to in/out etc)
    digitalWrite(GeneralADCDAC::CS_ADC, HIGH); // CS pins need to start high
    digitalWrite(GeneralADCDAC::CS_DAC, HIGH);

    GeneralADCDAC::dac.init();
    GeneralADCDAC::dac.resetOutputs();

    GeneralADCDAC::adc.init();
}

// Get a reference to the initiated DAC object, to be used directly
inline DAC8564 &getDAC()
{
    return GeneralADCDAC::dac;
}

// Get a reference to the initiated ADC object, to be used directly
inline ADS8684 &getADC()
{
    return GeneralADCDAC::adc;
}
