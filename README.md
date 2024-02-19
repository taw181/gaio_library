NPL Backplane
=============

Usage
-----

_This is a Kicad Template: this whole folder should be copied into your "...\Documents\kicad\template\" folder. It can then be used be starting a new Kicad project with the "New Project from Template (Ctrl+T)" option. Note that the folder name should not be changed: it must match the file names within this directory._

Child board template - v2.0
---------------------------

This project template is designed for projects intending to use the NPL backplane system and requiring a microprocessor. The ATMega328p is the same processor used by the Arduino, so this system is compatible with the Arduino IDE. However is is also fully galvanically isolated, preventing ground loops and other interference. 

The NPL backplane supports 160x100mm boards and provides various supply voltages, as well as 30 GPIO ports and an interface for RS485 - serial communication. Protocol implementation is outside the scope of this document, but the Modbus protocol is recommended.

Power lines are not guaranteed to be quiet so noise-senstive applications should implement their own filtering or use an external supply. Maximum current draw is t.b.c. but other than the +5 and +7V supply lines, other power supplies are expected to be relatively low current; intended for powering signal circuits only.

For a simple board that implements most power lines, see https://gitlab.npl.co.uk/Backplane/backplane_PSU. 

(c) 2021 Charles Baynham