/*************************************************************
  Download latest Blynk library here:
    https://github.com/blynkkk/blynk-library/releases/latest

  Blynk is a platform with iOS and Android apps to control
  Arduino, Raspberry Pi and the likes over the Internet.
  You can easily build graphic interfaces for all your
  projects by simply dragging and dropping widgets.

    Downloads, docs, tutorials: http://www.blynk.cc
    Sketch generator:           http://examples.blynk.cc
    Blynk community:            http://community.blynk.cc
    Follow us:                  http://www.fb.com/blynkapp
                                http://twitter.com/blynk_app

  Blynk library is licensed under MIT license
  This example code is in public domain.

 *************************************************************

  You’ll need:
   - Blynk IoT app (download from App Store or Google Play)
   - ESP32 board
   - Decide how to connect to Blynk
     (USB, Ethernet, Wi-Fi, Bluetooth, ...)

  There is a bunch of great example sketches included to show you how to get
  started. Think of them as LEGO bricks  and combine them as you wish.
  For example, take the Ethernet Shield sketch and combine it with the
  Servo example, or choose a USB sketch and add a code from SendData
  example.
 *************************************************************/

/**
 * FILL OUT THE FOLLOWING BASED ON YOUR TEMPLATE INFORMATION
 * 1. BLYNK_TEMPLATE_ID (line 47)
 * 2. BLYNK_TEMPLATE_NAME (line 48)
 * 3. BLYNK_AUTH_TOKEN (line 49)
 * 4. MY_SSID (line 53)
 * 5. MY_PASSWORD (line 54)
 */

/* Comment this out to disable prints and save space */
#define BLYNK_PRINT Serial

/* Fill-in your Template ID (only if using Blynk.Cloud) */
#define BLYNK_TEMPLATE_ID           "TMPL2ghwnbHzo"
#define BLYNK_TEMPLATE_NAME         "ESE5190 Lab4"
#define BLYNK_AUTH_TOKEN            "8uc-EK73VRS1IMeIbWvzRQPHkI68Bg7-"

// Your WiFi credentials.
// Set password to "" for open networks.
#define MY_SSID                     "AirPennNet-Device"
#define MY_PASSWORD                 "penn1740wifi"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

// You should get Auth Token in the Blynk App.
// Go to the Project Settings (nut icon).
char auth[] = BLYNK_AUTH_TOKEN;

const int PIN_UP = 10;
const int PIN_DOWN = 12;
const int DIFFICULTY = 6;

#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

// paddle up
BLYNK_WRITE(V0){
  int value = param.asInt();  // 1 Button Press, 0 Release

  digitalWrite(LED_BUILTIN, value); // Onboard LED on button press
  digitalWrite(PIN_UP, value);  // Drive Pin 10

  Serial.print("Blynk V0 (UP) State: ");
  Serial.println(value);
}

// paddle down
BLYNK_WRITE(V1){
  int value = param.asInt(); // 1 Button Press, 0 Release

  digitalWrite(LED_BUILTIN, value); // Onboard LED on button press
  digitalWrite(PIN_DOWN, value);  // Drive Pin 12

  Serial.print("Blynk V1 (DOWN) State: ");
  Serial.println(value);
}

// difficulty mode
BLYNK_WRITE(V2){
  int slider_value = param.asInt(); // 1 Button Press, 0 Release

  digitalWrite(DIFFICULTY, slider_value ? HIGH : LOW);   // 0 = Easy (LOW), 1 = Hard (HIGH)

  Serial.print("Slider Value: ");
  Serial.println(slider_value);
}

void setup()
{
  // Debug console
  Serial.begin(115200);

  // Output pins
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_UP, OUTPUT);
  pinMode(PIN_DOWN, OUTPUT);
  pinMode(DIFFICULTY, OUTPUT);

  // Default states
  digitalWrite(LED_BUILTIN, LOW);
  digitalWrite(PIN_UP, LOW);
  digitalWrite(PIN_DOWN, LOW);
  digitalWrite(DIFFICULTY, LOW);

  Blynk.begin(auth, MY_SSID, MY_PASSWORD);
}

void loop()
{
  Blynk.run();
}
