# SquirrelSchool

This GitHub repository contains code for monitoring the activity of RFID-tagged squirrels. A squirrel that is tagged and picked up by the RFID scanner will be registered on the Thingspeak online database. The RFID scanner module consists of an Arduino Uno, a DS3231 module, an SD Card Module (almost any SD Card Module will do), and an SD card (again, almost any SD Card will do). The SD Card acts as a local backup to the RFID scans that are being made to and from the Thingspeak database.

Secrets.h contains both the name of the wifi network and the password.  You can toggle back and forth by commenting and uncommenting the function inside Secrets.h.  Compile and upload the specific wifi name and password.  If you need to test away from a home wifi, you may need to use a mobile wifi hotspot.  

To create Thingspeak account visit: https://thingspeak.mathworks.com/login.

Clock can be re-calibrated by running the DS3231_simple.ino function in arduino and uploading it to the RFID Reader.

The name of the reader can be changed in the squirrels.ino file.  Make sure the name is written on the top of the reader and the inside of the reader, all matching up to the name in the code.  

The antennae wires are very fragile, handle them with care.  The antennae itself is pass-through, meaning that the small mammal that has the RFID chip will need to pass through the sensor "square" for the reader to register to the Thingspeak account.

All of the squirrel interactions should display in the Thingspeak account.
