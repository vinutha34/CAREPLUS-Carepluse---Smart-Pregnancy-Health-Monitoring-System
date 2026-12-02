#include <Wire.h>

#include <WiFi.h>
#include <ThingSpeak.h>

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "MAX30105.h"
#include "heartRate.h"

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#include <DFRobotDFPlayerMini.h>

#include <math.h>


// =====================================================
// WIFI / THINGSPEAK
// =====================================================

const char* WIFI_SSID = "SRC 24G";
const char* WIFI_PASSWORD = "src@internet";

unsigned long THINGSPEAK_CHANNEL_ID = 207264;
const char* THINGSPEAK_API_KEY = "09CIUWNI9XXLBTJ0";

WiFiClient client;
int fsms=0,hsms=0;

// =====================================================
// DFPLAYER
// =====================================================

HardwareSerial dfSerial(2);

DFRobotDFPlayerMini dfPlayer;

#define DFPLAYER_RX 16
#define DFPLAYER_TX 17

bool dfPlayerReady = false;


// =====================================================
// SPO2
// =====================================================

#define SPO2_SAMPLES 20

uint32_t irSamples[SPO2_SAMPLES];
uint32_t redSamples[SPO2_SAMPLES];

int spo2Value = 0;


// =====================================================
// OLED
// =====================================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);


// =====================================================
// SENSORS
// =====================================================

MAX30105 particleSensor;

Adafruit_MPU6050 mpu;


// =====================================================
// PINS
// =====================================================

#define SDA_PIN 21
#define SCL_PIN 22

#define BUZZER 27


// =====================================================
// HEART RATE
// =====================================================

const byte RATE_SIZE = 4;

byte rates[RATE_SIZE];

byte rateSpot = 0;

long lastBeat = 0;

float beatsPerMinute = 0;

int beatAvg = 0;

int maxHR = 0;


// =====================================================
// TEMPERATURE
// =====================================================

float sensorTemperature = 0;


// =====================================================
// ACTIVITY
// =====================================================

String activity = "Resting";


// =====================================================
// LAST MPU VALUES
// Used for ThingSpeak
// =====================================================

float lastAX = 0;
float lastAY = 0;
float lastAZ = 0;


// =====================================================
// FALL DETECTION
// =====================================================

float prevX_fall = 0;
float prevY_fall = 0;

bool firstRead = true;

float maxChange = 0;

bool fallDetected = false;


// =====================================================
// ABNORMAL
// =====================================================

int abnormalCount = 0;

bool abnormalStatus = false;


// =====================================================
// DISPLAY VALUES
// =====================================================

int displayHR = 0;

int displaySpO2 = 0;

float displayTemp = 0;

String displayActivity = "Resting";


// =====================================================
// FUNCTION DECLARATIONS
// =====================================================

float detectFall();

void updateActivity();

void showScanning();

void showResults();

void showFallAlert();

void beep();

void measureHealth();

void calculateSpO2_20Samples();

void playAbnormalAlert();

void playFallAlert();

void uploadThingSpeak();

void connectWiFi();

void initGSM()
{
 

  delay(2000);

  Serial.println("AT");
  delay(1000);

  Serial.println("ATE0");
  delay(500);

  Serial.println("AT+CMGF=1");
  delay(500);

  Serial.println("AT+CSCS=\"GSM\"");
  delay(500);

  Serial.println("GSM READY");
}
// =====================================================
// BUZZER
// =====================================================

void beep()
{
  digitalWrite(
    BUZZER,
    HIGH
  );

  delay(1000);

  digitalWrite(
    BUZZER,
    LOW
  );
}


// =====================================================
// DFPLAYER ABNORMAL ALERT
// =====================================================

void playAbnormalAlert()
{
  if (!dfPlayerReady)
    return;

  //Serial.println("DFPLAYER: Abnormal alert");

  // 0001.mp3
   if (      displayHR < 40 ||  displayHR > 120)
   {
  dfPlayer.playMp3Folder(1);
delay(10000);
}

  if ( displaySpO2 < 90)
   {
  dfPlayer.playMp3Folder(2);
delay(10000);
}
if ( displayTemp > 38.5)
   {
  dfPlayer.playMp3Folder(3);
delay(10000);
}

if(hsms==0)
{
sendSMS("Abnormal Health Condition found -HR:"+String(displayHR)+" SpO2:"+String(displaySpO2)+" Temp:"+String(displayTemp));
hsms=1;
}


}


// =====================================================
// DFPLAYER FALL ALERT
// =====================================================

void playFallAlert()
{
  if (!dfPlayerReady)
    return;

  //Serial.println("DFPLAYER: Fall alert");

  // 0002.mp3
  dfPlayer.playMp3Folder(4);
  delay(5000);
  if(fsms==0)
{
sendSMS("Fall Alert, and health parameters: HR:"+String(displayHR)+" SpO2:"+String(displaySpO2)+" Temp:"+String(displayTemp));
fsms=1;
}
}


// =====================================================
// WIFI CONNECTION
// =====================================================

void connectWiFi()
{
  //Serial.println();
  //Serial.println("Connecting WiFi...");

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  unsigned long start =
    millis();

  while (
    WiFi.status() != WL_CONNECTED &&
    millis() - start < 15000
  )
  {
    delay(500);

    //Serial.print(".");
  }

  //Serial.println();

  if (
    WiFi.status() == WL_CONNECTED
  )
  {
    //Serial.println("WiFi connected");

    //Serial.print("IP: ");

    Serial.println(
      WiFi.localIP()
    );
  }
  else
  {
    Serial.println(
      "WiFi connection failed"
    );
  }
}


// =====================================================
// THINGSPEAK UPLOAD
// =====================================================

void uploadThingSpeak()
{
  if (
    WiFi.status() != WL_CONNECTED
  )
  {
    //Serial.println(
   //   "WiFi disconnected. Reconnecting..."
   // );

    connectWiFi();
  }


  if (
    WiFi.status() != WL_CONNECTED
  )
  {
   // Serial.println(
   //   "ThingSpeak upload skipped"
   // );

    return;
  }


  // ---------------------------------------------------
  // Activity code
  //
  // 1 = Resting
  // 2 = Standing
  // 3 = Sitting
  // 4 = Walking
  // 5 = Lying
  // ---------------------------------------------------

  int activityCode = 1;


  if (activity == "Standing")
    activityCode = 2;

  else if (activity == "Sitting")
    activityCode = 3;

  else if (activity == "Walking")
    activityCode = 4;

  else if (activity == "Lying")
    activityCode = 5;


  // ---------------------------------------------------
  // Status code
  //
  // 0 = Normal
  // 1 = Abnormal
  // 2 = Fall
  // 3 = Abnormal + Fall
  // ---------------------------------------------------

  int statusCode = 0;


  if (
    abnormalStatus &&
    fallDetected
  )
  {
    statusCode = 3;
  }

  else if (fallDetected)
  {
    statusCode = 2;
  }

  else if (abnormalStatus)
  {
    statusCode = 1;
  }


  // ---------------------------------------------------
  // ThingSpeak fields
  // ---------------------------------------------------

  ThingSpeak.setField(
    1,
    displayHR
  );

  ThingSpeak.setField(
    2,
    displaySpO2
  );

  ThingSpeak.setField(
    3,
    displayTemp
  );

  ThingSpeak.setField(
    4,
    activityCode
  );

  ThingSpeak.setField(
    5,
    lastAX
  );

  ThingSpeak.setField(
    6,
    lastAY
  );

  ThingSpeak.setField(
    7,
    lastAZ
  );

  ThingSpeak.setField(
    8,
    statusCode
  );


  //Serial.println();
  //Serial.println(
   // "Uploading to ThingSpeak..."
  //);


  int response =
    ThingSpeak.writeFields(
      THINGSPEAK_CHANNEL_ID,
      THINGSPEAK_API_KEY
    );


  if (
    response == 200
  )
  {
  //  Serial.println(
   //   "ThingSpeak update successful"
  //  );
  }
  else
  {
   // Serial.print(
   //   "ThingSpeak error: "
   // );

    //Serial.println(
   //   response
   // );
  }
}


// =====================================================
// SPO2 CALCULATION
// =====================================================

void calculateSpO2_20Samples()
{
  float irAverage = 0;
  float redAverage = 0;


  // ---------------------------------------------------
  // Calculate averages
  // ---------------------------------------------------

  for (
    int i = 0;
    i < SPO2_SAMPLES;
    i++
  )
  {
    irAverage +=
      irSamples[i];

    redAverage +=
      redSamples[i];
  }


  irAverage /=
    SPO2_SAMPLES;

  redAverage /=
    SPO2_SAMPLES;


  // ---------------------------------------------------
  // AC components
  // ---------------------------------------------------

  float irAC = 0;
  float redAC = 0;


  for (
    int i = 0;
    i < SPO2_SAMPLES;
    i++
  )
  {
    irAC +=
      fabs(
        (float)irSamples[i] -
        irAverage
      );

    redAC +=
      fabs(
        (float)redSamples[i] -
        redAverage
      );
  }


  irAC /=
    SPO2_SAMPLES;

  redAC /=
    SPO2_SAMPLES;


  // ---------------------------------------------------
  // Ratio of ratios
  // ---------------------------------------------------

  if (
    irAverage > 0 &&
    redAverage > 0 &&
    irAC > 0
  )
  {
    float R =
      (redAC / redAverage) /
      (irAC / irAverage);


    float calculated =
      110.0 -
      25.0 * R;


    if (
      calculated >= 70 &&
      calculated <= 100
    )
    {
      spo2Value =
        (int)calculated;
    }
  }


  // Serial.print(
  //   "SpO2 = "
  // );

  // Serial.print(
  //   spo2Value
  // );

  // Serial.println("%");
}


// =====================================================
// COLLECT 20 SPO2 SAMPLES
// =====================================================

void collectSpO2Samples()
{
  for (
    int i = 0;
    i < SPO2_SAMPLES;
    i++
  )
  {
    while (
      !particleSensor.available()
    )
    {
      particleSensor.check();
    }


    irSamples[i] =
      particleSensor.getIR();

    redSamples[i] =
      particleSensor.getRed();


    particleSensor.nextSample();


    delay(40);
  }


  calculateSpO2_20Samples();
}


// =====================================================
// FALL DETECTION
// =====================================================

float detectFall()
{
  sensors_event_t a;
  sensors_event_t g;
  sensors_event_t temp;


  mpu.getEvent(
    &a,
    &g,
    &temp
  );


  float currX =
    a.acceleration.x;

  float currY =
    a.acceleration.y;


  if (firstRead)
  {
    prevX_fall =
      currX;

    prevY_fall =
      currY;

    firstRead =
      false;

    return 0;
  }


  float deltaX =
    fabs(
      currX -
      prevX_fall
    );


  float deltaY =
    fabs(
      currY -
      prevY_fall
    );


  float change =
    max(
      deltaX,
      deltaY
    );


  prevX_fall =
    currX;

  prevY_fall =
    currY;


  return change;
}


// =====================================================
// ACTIVITY DETECTION
// =====================================================

void updateActivity()
{
  sensors_event_t a;
  sensors_event_t g;
  sensors_event_t temp;


  mpu.getEvent(
    &a,
    &g,
    &temp
  );


  float ax =
    a.acceleration.x;

  float ay =
    a.acceleration.y;

  float az =
    a.acceleration.z;


  // Save for ThingSpeak

  lastAX = ax;
  lastAY = ay;
  lastAZ = az;


  // ---------------------------------------------------
  // Total acceleration
  // ---------------------------------------------------

  float total =
    sqrt(
      ax * ax +
      ay * ay +
      az * az
    );


  // ---------------------------------------------------
  // Dynamic acceleration
  // ---------------------------------------------------

  float dynamic =
    fabs(
      total - 9.81
    );


  // ---------------------------------------------------
  // Tilt
  // ---------------------------------------------------

  float pitch =
    atan2(
      ax,
      sqrt(
        ay * ay +
        az * az
      )
    )
    *
    180.0 /
    PI;


  float roll =
    atan2(
      ay,
      sqrt(
        ax * ax +
        az * az
      )
    )
    *
    180.0 /
    PI;


  float tilt =
    max(
      fabs(pitch),
      fabs(roll)
    );


  // ---------------------------------------------------
  // WALKING
  // ---------------------------------------------------

  if (
    dynamic > 1.5
  )
  {
    activity =
      "Walking";
  }


  // ---------------------------------------------------
  // STATIONARY
  // ---------------------------------------------------

  else if (
    dynamic < 0.6 &&
    total > 8.5 &&
    total < 11.0
  )
  {
    if (
      tilt > 60
    )
    {
      activity =
        "Lying";
    }

    else if (
      tilt < 25
    )
    {
      activity =
        "Standing";
    }

    else if (
      tilt >= 25 &&
      tilt <= 60
    )
    {
      activity =
        "Sitting";
    }

    else
    {
      activity =
        "Resting";
    }
  }

  else
  {
    activity =
      "Resting";
  }


  // ---------------------------------------------------
  // SERIAL
  // ---------------------------------------------------

//   Serial.print("AX=");
//   Serial.print(ax, 2);

//   Serial.print(" AY=");
//   Serial.print(ay, 2);

//   Serial.print(" AZ=");
//   Serial.print(az, 2);

//   Serial.print(" Total=");
//   Serial.print(total, 2);

//   Serial.print(" Dynamic=");
//   Serial.print(dynamic, 2);

//   Serial.print(" Pitch=");
//   Serial.print(pitch, 1);

//   Serial.print(" Roll=");
//   Serial.print(roll, 1);

//   Serial.print(" Tilt=");
//   Serial.print(tilt, 1);

//   Serial.print(" Activity=");
//   Serial.println(activity);
 }


// =====================================================
// OLED SCANNING
// =====================================================

void showScanning()
{
  display.clearDisplay();

  display.setTextSize(1);


  display.setCursor(0, 0);

  display.print("HR: ");

  if (
    displayHR > 0
  )
    display.print(displayHR);
  else
    display.print("--");

  display.println(" BPM");


  display.setCursor(0, 12);

  display.print("SpO2: ");

  if (
    displaySpO2 > 0
  )
    display.print(displaySpO2);
  else
    display.print("--");

  display.println("%");


  display.setCursor(0, 24);

  display.print("Temp: ");

  display.print(
    displayTemp,
    1
  );

  display.println(" C");


  display.setCursor(0, 36);

  display.print("Act: ");

  display.println(
    displayActivity
  );


  display.setCursor(0, 52);

  display.print(
    "Scanning..."
  );


  display.display();
}


// =====================================================
// OLED RESULTS
// =====================================================

void showResults()
{
  display.clearDisplay();

  display.setTextSize(1);


  display.setCursor(0, 0);

  display.print("HR: ");

  if (
    displayHR > 0
  )
    display.print(displayHR);
  else
    display.print("--");

  display.println(" BPM");


  display.setCursor(0, 12);

  display.print("SpO2: ");

  if (
    displaySpO2 > 0
  )
    display.print(displaySpO2);
  else
    display.print("--");

  display.println("%");


  display.setCursor(0, 24);

  display.print("Temp: ");

  display.print(
    displayTemp,
    1
  );

  display.println(" C");


  display.setCursor(0, 36);

  display.print("Act: ");

  display.println(
    displayActivity
  );


  display.setCursor(0, 52);

  if (
    abnormalStatus
  )
  {
    display.print(
      "!! ABNORMAL !!"
    );
  }
  else
  {
    display.print(
      "STATUS: NORMAL"
    );
  }


  display.display();
}


// =====================================================
// FALL OLED
// =====================================================

void showFallAlert()
{
  display.clearDisplay();

  display.setTextSize(2);

  display.setCursor(20, 0);

  display.println(
    "FALL"
  );

  display.setCursor(5, 20);

  display.println(
    "DETECTED"
  );

  display.setTextSize(1);

  display.setCursor(15, 45);

  display.println(
    "CHECK PATIENT!"
  );

  display.setCursor(0, 56);

  display.println(
    "ALERT: FALL"
  );

  display.display();
}


// =====================================================
// 15 SECOND HEALTH MEASUREMENT
// =====================================================

void measureHealth()
{
  // ===================================================
  // CHECK FINGER
  // ===================================================

  long irValue =
    particleSensor.getIR();


  if (
    irValue < 50000
  )
  {
    display.clearDisplay();

    display.setTextSize(1);

    display.setCursor(0, 20);

    display.println(
      "Place Finger"
    );

    display.setCursor(0, 35);

    display.println(
      "on MAX30105"
    );

    display.display();

    delay(500);

    return;
  }


  // ===================================================
  // RESET SCAN VARIABLES
  // ===================================================

  maxHR = 0;

  beatAvg = 0;

  maxChange = 0;

  fallDetected = false;


  firstRead = true;


  // ===================================================
  // SCAN START
  // ===================================================

  showScanning();


  // Serial.println();

  // Serial.println(
  //   "15 SECOND SCAN START"
  // );


  unsigned long startTime =
    millis();


  // ===================================================
  // 15 SECOND LOOP
  // ===================================================

  while (
    millis() - startTime < 15000
  )
  {
    // -------------------------------------------------
    // MAX30105 FIFO update
    // -------------------------------------------------

    particleSensor.check();


    // -------------------------------------------------
    // FALL
    // -------------------------------------------------

    float change =
      detectFall();


    if (
      change > maxChange
    )
    {
      maxChange =
        change;
    }


    // -------------------------------------------------
    // ACTIVITY
    // -------------------------------------------------

    updateActivity();


    // -------------------------------------------------
    // HEART RATE
    // -------------------------------------------------

    long irValue =
      particleSensor.getIR();


    if (
      checkForBeat(irValue)
    )
    {
      long delta =
        millis() -
        lastBeat;


      lastBeat =
        millis();


      beatsPerMinute =
        60.0 /
        (delta / 1000.0);


      if (
        beatsPerMinute < 255 &&
        beatsPerMinute > 20
      )
      {
        rates[rateSpot++] =
          (byte)beatsPerMinute;


        rateSpot %=
          RATE_SIZE;


        beatAvg = 0;


        for (
          byte x = 0;
          x < RATE_SIZE;
          x++
        )
        {
          beatAvg +=
            rates[x];
        }


        beatAvg /=
          RATE_SIZE;


        if (
          beatAvg > maxHR
        )
        {
          maxHR =
            beatAvg;
        }
      }
    }


    // -------------------------------------------------
    // FALL THRESHOLD
    // -------------------------------------------------

    if (
      change > 8.0
    )
    {
      fallDetected =
        true;


      // Serial.println(
      //   "!!! FALL DETECTED !!!"
      // );


      break;
    }


    delay(10);
  }


  // ===================================================
  // FALL HANDLING
  // ===================================================

  if (
    fallDetected
  )
  {
    showFallAlert();

    beep();

    playFallAlert();


    Serial.println(
      "DFPlayer FALL AUDIO PLAYED"
    );


    // -------------------------------------------------
    // Upload fall event
    // -------------------------------------------------

    uploadThingSpeak();


    delay(3000);

    return;
  }


  // ===================================================
  // TEMPERATURE
  // ===================================================

  sensorTemperature =
    particleSensor.readTemperature();


  // ===================================================
  // UPDATE STORED VALUES
  // ===================================================

  if (
    maxHR > 0
  )
  {
    displayHR =
      maxHR;
  }


  displayTemp =
    sensorTemperature;


  displayActivity =
    activity;


  // ===================================================
  // SpO2 - 20 SAMPLES
  // ===================================================

  collectSpO2Samples();


  displaySpO2 =
    spo2Value;


  // ===================================================
  // ABNORMAL CHECK
  // ===================================================

  abnormalStatus =
    false;


  // ---------------------------------------------------
  // HEART RATE
  // ---------------------------------------------------

  if (
    displayHR > 0
  )
  {
    if (
      displayHR < 40 ||
      displayHR > 120
    )
    {
      abnormalStatus =
        true;
    }
  }


  // ---------------------------------------------------
  // SpO2
  // ---------------------------------------------------

  if (
    displaySpO2 > 0 &&
    displaySpO2 < 94
  )
  {
    abnormalStatus =
      true;
  }


  // ===================================================
  // ABNORMAL ALERT
  // ===================================================

  if (
    abnormalStatus
  )
  {
    abnormalCount++;


    // Serial.println(
    //   "!!! ABNORMAL HEALTH CONDITION !!!"
    // );


    beep();


    // DFPlayer voice

   


    if (
      abnormalCount >= 3
    )
    {
      // Serial.println(
      //   "3 ABNORMAL READINGS"
      // );
    }
  }

  else
  {
    abnormalCount =
      0;
  }


  // ===================================================
  // DISPLAY
  // ===================================================

  showResults();

 playAbnormalAlert();  


  // ===================================================
  // THINGSPEAK
  // ===================================================

  uploadThingSpeak();


  // ===================================================
  // WAIT
  // ===================================================

  delay(2000);
}
bool sendSMS(String message)
{
  Serial.println("AT+CMGF=1");
  delay(500);

  Serial.print("AT+CMGS=\"");
  Serial.print("9885096867");
  Serial.println("\"");

  delay(1000);

  Serial.print(message);

  delay(500);

  Serial.write(26);

  delay(5000);

  return true;
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
   Serial.begin(9600);


  pinMode(
    BUZZER,
    OUTPUT
  );

  digitalWrite(
    BUZZER,
    LOW
  );


  // ===================================================
  // I2C
  // ===================================================

  Wire.begin(
    SDA_PIN,
    SCL_PIN
  );


  // ===================================================
  // OLED
  // ===================================================

  if (
    !display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDR
    )
  )
  {
    

    while (1);
  }


  display.clearDisplay();

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setTextSize(1);


  display.setCursor(0, 0);

  display.println(
    "HEALTH MONITOR"
  );


  display.setCursor(0, 20);

  display.println(
    "Initializing..."
  );


  display.display();


  delay(1500);


  // ===================================================
  // MAX30105
  // ===================================================

  if (
    !particleSensor.begin(
      Wire,
      I2C_SPEED_FAST
    )
  )
  {
    

    display.clearDisplay();

    display.setCursor(0, 0);

    display.println(
      "MAX30105 ERROR"
    );

    display.display();


    while (1);
  }


  particleSensor.setup();


  particleSensor.setPulseAmplitudeRed(
    0x0A
  );


  particleSensor.setPulseAmplitudeGreen(
    0
  );


  // ===================================================
  // MPU6050
  // ===================================================

  if (
    !mpu.begin()
  )
  {
    
    display.clearDisplay();

    display.setCursor(0, 0);

    display.println(
      "MPU6050 ERROR"
    );

    display.display();


    while (1);
  }


  // ===================================================
  // DFPLAYER
  // ===================================================

 


  dfSerial.begin(
    9600,
    SERIAL_8N1,
    DFPLAYER_RX,
    DFPLAYER_TX
  );


  if (
    dfPlayer.begin(
      dfSerial
    )
  )
  {
    dfPlayerReady =
      true;


    Serial.println(
      "DFPlayer OK"
    );


    dfPlayer.volume(
      25
    );


    dfPlayer.EQ(
      DFPLAYER_EQ_NORMAL
    );
  }

  else
  {
    dfPlayerReady =
      false;


   


    // System still continues
  }


  // ===================================================
  // WIFI
  // ===================================================

  connectWiFi();


  // ===================================================
  // THINGSPEAK
  // ===================================================

  ThingSpeak.begin(
    client
  );


  // ===================================================
  // READY
  // ===================================================




  display.clearDisplay();


  display.setCursor(0, 0);

  display.println(
    "SYSTEM READY"
  );


  display.setCursor(0, 20);

  display.println(
    "Place Finger"
  );


  display.setCursor(0, 35);

  display.println(
    "on MAX30105"
  );


  display.display();


  delay(2000);
}


// =====================================================
// MAIN LOOP
// =====================================================

void loop()
{
  measureHealth();
}