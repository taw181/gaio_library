#pragma once

#include <ADS8684.h>
#include <DAC8564.h>


namespace GeneralAIO
{
    // Forward declarations of singletons, defined in GeneralAIO.cpp
    extern ADS8684 adc;
    extern DAC8564 dac;
}

// Setup the SPI, pins etc. required to communicate with the ADC and DAC
void setupChips();

// Get a reference to the initiated DAC object, to be used directly
inline DAC8564 &getDAC()
{
    return GeneralAIO::dac;
}

// Get a reference to the initiated ADC object, to be used directly
inline ADS8684 &getADC()
{
    return GeneralAIO::adc;
}
