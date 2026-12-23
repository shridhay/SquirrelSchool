# SquirrelSchool

This GitHub repository contains code for running the RFID readers tagged to the squirrels. A squirrel that is tagged and picked up by the RFID scanner will be registered on the Thingspeak online database. The RFID scanner module consists of an Arduino Uno, a DS3231 module, an SD Card Module (almost any SD Card Module will do), and an SD card.  

Secrets.h contains both the name of the wifi network and the password.  Toggle back and forth using the comment function inside Secrets.h.  Compile and upload the specific wifi name and password.  If you need to test away from a home wifi, you may need to use a wifi mobile hotspot.  

Clock can be re-calibrated by running the DS3231_simple.ino function in arduino and uploading it to the RFID Reader.

The name of the reader can be changed insde of the squirrels arduino code.  Make sure the name is written on the top of the reader and the inside of the reader, all matching up to the name in the code.  

The antennae wires are very fragile, handle them with care.  The antennae itself is pass-through, meaning that the small mammal that has the RFID chip will need to pass through the sensor "square" for the reader to register to the Thingspeak account.

All of the squirrel interactions should display in the Thingspeak account.


