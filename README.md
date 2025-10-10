General ADC DAC board - software library
========================================

This is the software library to accompany the general-purpose ADC / DAC board in
use in the ICL Ultracold Strontium Laboratory. Updates to this repository are
deployable to all boards currently in use: they must therefore be backwards
compatible.


Flashing
--------

Once set up, the microcontroller will behave like an Arduino Nano so you can
program it using the Arduino IDE. Instead, though, we recommend the PlatformIO
extension for Visual Studio Code which manages more complex projects more
easily. 

Initial setup
-------------

If you have a brand new board, you will need to flash the bootloader. This is a
one-off operation. To do so:

1. Reenable flashing using the ENABLE_FLASH switch (rev 1.1 of the board has this enabled by default)
2. Power the board using whatever power supply you usually use (e.g. the backplane)
3. Flash the `utility-with-bootloader.elf` production file, writing fuses and EEPROM.


You can now progam the device as if it were an Arduino Nano.
* Open the Arduino IDE
* Connect via USB
* Set Tools -> Port to the new virtual COM port
* Set Tools -> Board to "Arduino Nano"
* ...and Tools -> Processor to "ATmega328P (Old bootloader)"
* Flash a test script like Blink.ino to confirm that everything works
* Remember to disable flashing via the hardware switch once you've finished, otherwise your board will reset every time you connect to it