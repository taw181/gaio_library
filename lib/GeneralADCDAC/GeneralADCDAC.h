#include <ADS8684.h>
#include <DAC8564.h>

// Initiate the hardware
void setupChips();

// Get a reference to the initiated DAC object, to be used directly
DAC8564 &getDAC();

// Get a reference to the initiated ADC object, to be used directly
ADS8684 &getADC();
