/* 
 *  RFID Reader with real time clock and SD card capability
 *  Developed by Fahd Althukair and Fangyu Wu
 *  falthukair@berkeley.edu
 *  fangyuwu@berkeley.edu
 *  
 *  Supervised by Professor Alexandre Bayen
 *  bayen@berkeley.edu
 *  
 *  Equipments used:
 *    - Arduino Uno
 *    - 134.2 KHz RFID reader module with antenna
 *    - DS3231 Real time clock module
 *    - microSD card module
 *    
 *    DS3231 Library Source:
 *    http://robojax.com/node/1079
 */

#include <Arduino.h>
#include <SoftwareSerial.h>
#include <SPI.h>
#include <SD.h>
#include <Wire.h>
#include <DS3231.h>
#include <WiFiNINA.h>
#include "ThingSpeak.h"
#include "secrets.h"


char DEVICE_ID[] = "Monica"; //Specific Arduino ID should be changed when using a network of Arduinos
char ssid[] = SECRET_SSID;   // your network SSID (name) 
char pass[] = SECRET_PASS;   // your network password
WiFiClient  client;
unsigned long myChannelNumber = SECRET_CH_ID;   //ThingSpeak channel number
const char * myWriteAPIKey = SECRET_WRITE_APIKEY;   //ThingSpeak channel write API key

SoftwareSerial RFID(2, 3);

byte b;
byte buffer[30];
byte XOR;
byte inverted;
boolean started = false;
uint64_t index;
uint32_t value;
uint32_t tagID;
boolean haveRead;
int sdPin = 10;
File myFile;
DS3231 clock;
RTCDateTime dt;

char currentTime [9]; 
char currentDate [11];
struct queue * tagQueue;
int counter = 0; //counter to delay trials to send tag info to the cloud

/* standard linked list element */
struct itemStruct {
    struct  itemStruct *next;
    uint32_t tagID;
    char readDate [11];
    char readTime [9];
};

struct queue {
    struct itemStruct *head;  /* dequeue this next */
    struct itemStruct *tail;  /* enqueue after this */
};


void setup() {
  Serial.begin(9600);
  RFID.begin(9600);
  clock.begin();

  // check for the WiFi module:
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with WiFi module failed!");
    // don't continue
    while (true);
  }

  while (!Serial || !RFID) {
    ; // wait for serial port to connect. Needed for native USB port only
    }
    Serial.print("Initializing SD card...");
    if (!SD.begin(sdPin)) {
    Serial.println("initialization failed!");
    while (1);
    }
    Serial.println("initialization done.");

    //Initialize ThingSpeak
    ThingSpeak.begin(client);  

    //Initialize Queue to store tag information in case data cannot be sent to cloud
    tagQueue = queueCreate();
}

void loop() {
  // Connect or reconnect to WiFi
  if(WiFi.status() != WL_CONNECTED){
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    while(WiFi.status() != WL_CONNECTED){
      WiFi.begin(ssid, pass); // Connect to WPA/WPA2 network. Change this line if using open or WEP network
      Serial.print(".");
      delay(5000);     
    } 
    Serial.println("\nConnected.");
  }
  
  haveRead = readTag();
  if (haveRead) {
    //If a tag is read update the currentTime and currentDate variables
    updateDateTime();

    //Save tag to the SD card
    saveTag();

    //Insert tag information to the queue
    insertItem();

    //reset counter
    counter = 0;
    Serial.println("Saved");
  }

  //If the queue is not empty and the counter is 10 (waited for a second)
  // then try saving to cloud and reset counter
  if (queueEmpty() != 1 && counter == 10) {
    saveCloud();
    counter = 0;
  }

  counter += 1;
  delay(100);

}

// Function to read tag. Returns True if tag is read successfully and False if an error occured.
boolean readTag() {
  while (RFID.available()) {
    b = RFID.read();
    if (b == 0x02) {
      index = 0;
      started = true;
    }
    if (started) {
      buffer[index++] = b;
      if (b == 0x03) {
        started = false;
        // Display the received data
        Serial.print("Received data: ");
        for (int idx = 0; idx < index; idx++) {
          if (buffer[idx] < 0x10) {
            Serial.print("0");
          }
          Serial.print(buffer[idx], HEX);
          Serial.print(" ");
        }
        Serial.println("");

        // Check we received the message OK
        // XOR checksum on bytes 01-26 should match byte 27
        XOR = buffer[1];
        for (int x = 2; x <= 26; x++) {
          XOR ^= buffer[x];
        }
        Serial.print("Calculated checksum: ");
        Serial.print(XOR, HEX);

        if (XOR == buffer[27]) {
          Serial.println(" (Correct)");
        } else {
          Serial.println(" (Error)");
          return false;
        }

        // Check the inverted XOR checksum
        inverted = ~XOR;
        Serial.print("Inverted checksum: ");
        Serial.print(inverted, HEX);
        if (inverted == buffer[28]) {
          Serial.println(" (Correct)");
        } else {
          Serial.println(" (Error)");
          return false;
        }
        
        // Extract the card number from bytes 01 (LSB) - 10 (MSB)
        value = 0;
        Serial.print("This is my buffer[x] from 1 to 10: ");
        for (int x = 10; x >= 1; x--) {
          Serial.print(buffer[x], HEX);
          if(buffer[x] <= '9') {
            value = (value<<4) + buffer[x] - '0';  
          } else {
            value = (value<<4) + buffer[x] - '7';
          }  
        }
        Serial.println("");

        Serial.print("Card number: ");
        Serial.println(value);
        tagID = value;

        // Extract the country number from bytes 11 (LSB) - 14 (MSB).
        value = 0;
        for (int x = 14; x >= 11; x--) {
          if(buffer[x] <= '9') {
            value = (value<<4) + buffer[x] - '0';
          } else {
            value = (value<<4) + buffer[x] - '7';
          }  
        }
        Serial.print("Country number: ");
        Serial.println(value);

        // Extract the Data Block from byte 15
        Serial.print("Data block: ");
        Serial.println(buffer[15] - '0');

        // Extract the Animal Flag from byte 16
        Serial.print("Animal flag: ");
        Serial.println(buffer[16] - '0');
        Serial.println("\r");
        return true;
      }
    }
  }
  return false;
}

//Function to save a tag to the SD card. Uses the clock to extract current time and date. 
//The saving formate is "Month-Day-Year Hour:Minute:Second TagID"
void saveTag() {
  //Open a file in the specified name in writing mode or create one if it does not exist.
  myFile = SD.open("tagData.txt", FILE_WRITE);
  
  if (myFile) {
    //Print date and time into the SD card file
    myFile.print(currentDate);
    myFile.print(" ");
    myFile.print(currentTime);
    myFile.print(" ");

    //Print the tag ID into the SD card file
    myFile.println(tagID);
    // close the file:
    myFile.close();
  } else {
    // if the file didn't open, print an error:
    Serial.println("error opening test.txt");
  }
}


//Function to connect to ThingSpeak and upload tag data from queue
void saveCloud (){
    //Get a queue element
    struct itemStruct * tagItem = removeItem();
    
    //Set tagID, currentTime, and currentDate variables to element data
    tagID = tagItem->tagID;
    memcpy(currentTime, tagItem->readTime, 9);
    memcpy(currentDate, tagItem->readDate, 11);
    
    //Set the fields with the values
    ThingSpeak.setField(1, currentDate);
    ThingSpeak.setField(2, currentTime);
    ThingSpeak.setField(3, DEVICE_ID);
    ThingSpeak.setField(4, (long) tagID);
    
    // write to the ThingSpeak channel
    int x = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    if(x == 200){
      Serial.println("Channel update successful.");
      //Free malloc'd space if the element was successfully sent to the cloud
      free(tagItem);
    }
    else{
      //If the element was not able to be sent to the cloud insert it to the queue again
      insertItem();
      Serial.println("Problem updating channel. HTTP error code " + String(x));
    }
}


//Function to update the currentTime and currentDate variables using the clock module
void updateDateTime() {
  dt = clock.getDateTime();
  snprintf(currentTime, 9, "%d:%d:%d", dt.hour, dt.minute, dt.second);
  snprintf(currentDate, 11, "%d-%d-%d", dt.month, dt.day, dt.year);
}


//Function to create a new empty queue
struct queue * queueCreate() {
    struct queue *q;

    q = malloc(sizeof(struct queue));

    q->head = q->tail = 0;

    return q;
}

// Function to add a new value to back of queue
void insertItem() {
    struct itemStruct *e;

    e = malloc(sizeof(struct itemStruct));
    //assert(e);

    e->tagID = tagID;
    memcpy(e->readDate, currentDate, 11);
    memcpy(e->readTime, currentTime, 9);
    

    //Because I will be the tail, nobody is behind me
    e->next = 0;

    if(tagQueue->head == 0) {
        //If the queue was empty, I become the head
        tagQueue->head = e;
    } else {
        //Otherwise I get in line after the old tail
        tagQueue->tail->next = e;
    }

    //I become the new tail 
    tagQueue->tail = e;
}

// Function to check if the queue is empty
int queueEmpty() {
    return (tagQueue->head == 0);
}

// Function to remove and return value from front of queue
struct itemStruct * removeItem() {
    struct itemStruct *e;

    //assert(!queueEmpty(q));


    //patch out first element
    e = tagQueue->head;
    tagQueue->head = e->next;

    return e;
}
