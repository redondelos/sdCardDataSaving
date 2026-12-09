#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>

// ESP32 I2C pins
#define SDA_PIN 21
#define SCL_PIN 22

void i2cScanner();

// ==============================================================
//                  RTC MODULE CONFIGURATION
// --------------------------------------------------------------
// Create RTC object
RTC_DS3231 rtc;
void initializeRTC();
void printDateTime();
String getDateTime();
bool rtcReady = false;

// ==============================================================
//                    SD CARD MODULE CONFIG
// --------------------------------------------------------------
// NOTE: SD Card must be in MS-DOS (FAT32) format
// --------------------------------------------------------------
// SPI pin configuration
#define SD_CS 13
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18

void initializeSD();
void retrieveCardInfo();
bool sdReady = false;

// Define file path
const char *filePath = "/measurements_rtc.csv";
// Create CSV
void createCSV(const char *filePath);
// Append test data to CSV
void appendCSV(const char *filePath);
// Save sensor data to CSV
void saveToSd(float t, float h, float p, const char *filePath);

// ==============================================================
//                          BME280 Sensor
// --------------------------------------------------------------
#define SEALEVELPRESSURE_HPA (1013.25) // hPa
Adafruit_BME280 bme;

// Declare a struct to define the values that sensor reading function should return
struct BME280Readings
{
  float t;
  float h;
  float p;
  bool valid;
};

// Declare a function to return sensor reading values
BME280Readings readBME280();

// Declare function to print things in serial monitor
void printSerial(float t, float h, float p);
// ==============================================================

// Time interval for sensor reading
const unsigned long INTERVAL = 2000; // ms
unsigned long lastRun = 0;

// Time interval for data saving
const unsigned long INTERVAL_DATA = 60000; // ms
unsigned long lastRun_data = 0;
// ==============================================================

void setup()
{
  Serial.begin(115200);

  // Initialize SDA and SCL pins
  Wire.begin(SDA_PIN, SCL_PIN); // SDA, SCL

  // BME 280 sensor
  if (!bme.begin(0x76))
  {
    Serial.println("BME280 not found. Check wiring/address.");
    while (1)
      ;
  }
  Serial.println("BME280 ready.");

  // Initialize SPI with our selected pins
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  Serial.println("SPI initialized.");

  // -------------------------------------------------
  // Initialize RTC Module
  // -------------------------------------------------
  initializeRTC();

  // -------------------------------------------------
  // Initialize SD Card
  // -------------------------------------------------
  initializeSD();
  retrieveCardInfo();
  // -------------------------------------------------

  // -------------------------------------------------
  //              Initialize CSV file
  // -------------------------------------------------
  // Create csv file and headers
  createCSV(filePath);
  // -------------------------------------------------

  // -------------------------------------------------
  // Append test data to SD card
  // -------------------------------------------------
  // appendCSV(filePath);
  // -------------------------------------------------

  // Scan I2C devices
  i2cScanner();
}

void loop()
{
  if (millis() - lastRun >= INTERVAL)
  {
    lastRun = millis();

    // Get values from DHT22 sensor
    BME280Readings readings = readBME280();

    // Print DHT22 values in serial monitor
    printSerial(readings.t, readings.h, readings.p);

    printDateTime();
  };

  if (millis() - lastRun_data >= INTERVAL_DATA)
  {
    lastRun_data = millis();

    // Get values from DHT22 sensor
    BME280Readings readings = readBME280();

    // Save data to SD Card
    if (sdReady && rtcReady)
    {
      saveToSd(readings.t, readings.h, readings.p, filePath);
    }
    else
    {
      Serial.println("Measurement not saved: SD or RTC unavailable.");
    }
  };
};

BME280Readings readBME280()
{
  // Read temperature as Celsius (the default)
  float t = bme.readTemperature();
  // Read humidity (%)
  float h = bme.readHumidity();
  // Read pressure (divided by 100 to get hPa)
  float p = bme.readPressure() / 100.0F;

  // Check if any reads failed and exit early (to try again).
  if (isnan(t) || isnan(h) || isnan(p))
  {
    Serial.println(F("Failed to read from DHT sensor!"));
    return {0, 0, 0, false};
  }

  return {t, h, p, true};
};

void printSerial(float t, float h, float p)
{
  Serial.print(F("Temperature: "));
  Serial.print(t);
  Serial.print(F("ºC Humidity: "));
  Serial.print(h);
  Serial.print("% Pressure: ");
  Serial.print(p);
  Serial.println(F("hPa"));
};

void initializeSD()
{
  // SD CARD MODULE CONFIG
  Serial.println("\n--- SD CARD DIAGNOSTICS ---");
  // Initialize SD card at a conservative SPI frequency (1 MHz)
  if (!SD.begin(SD_CS, SPI, 1000000))
  {

    Serial.println("ERROR: SD card initialization failed!");
    sdReady = false;

    // Check whether a card was detected
    if (SD.cardType() == CARD_NONE)
    {
      Serial.println("No SD card detected.");
    }

    return;
  }

  Serial.println("SUCCESS: SD card initialized!");
  sdReady = true;
}

void retrieveCardInfo()
{
  // Retrieve card information
  uint8_t cardType = SD.cardType();

  Serial.print("Card type: ");

  if (cardType == CARD_MMC)
  {
    Serial.println("MMC");
  }
  else if (cardType == CARD_SD)
  {
    Serial.println("SDSC");
  }
  else if (cardType == CARD_SDHC)
  {
    Serial.println("SDHC / SDXC");
  }
  else
  {
    Serial.println("Unknown");
  }

  uint64_t cardSize = SD.cardSize() / (1024 * 1024);

  Serial.print("Card capacity: ");
  Serial.print(cardSize);
  Serial.println(" MB");
}

void initializeRTC()
{
  if (!rtc.begin())
  {
    Serial.println("ERROR: RTC not detected!");
    rtcReady = false;
    return;
  }

  Serial.println("RTC detected successfully!");
  rtcReady = true;

  // Check whether the RTC lost power
  if (rtc.lostPower())
  {
    Serial.println("RTC lost power. Setting compile time...");

    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void printDateTime()
{
  // Read current date and time
  DateTime now = rtc.now();

  char dateBuffer[11];
  char timeBuffer[9];

  sprintf(dateBuffer, "%04d-%02d-%02d",
          now.year(), now.month(), now.day());

  sprintf(timeBuffer, "%02d:%02d:%02d",
          now.hour(), now.minute(), now.second());

  Serial.print("Date: ");
  Serial.print(dateBuffer);

  Serial.print(" | Time: ");
  Serial.println(timeBuffer);
}

String getDateTime()
{
  // Read current date and time
  DateTime now = rtc.now();

  char buff[21];

  snprintf(buff, sizeof(buff), "%04d-%02d-%02d,%02d:%02d:%02d",
           now.year(), now.month(), now.day(),
           now.hour(), now.minute(), now.second());
  return String(buff);
}

void createCSV(const char *filePath)
{
  if (sdReady)
  {
    // Create file and write headers if it doesn't exist
    if (!SD.exists(filePath))
    {
      File file = SD.open(filePath, FILE_WRITE);

      if (!file)
      {
        Serial.println("Error creating CSV file!");
        sdReady = false;
        return;
      }

      Serial.println("Creating CSV file...");

      file.println("Date,Time,Temperature_C,Humidity_pct,Pressure_hPa");

      file.close();

      Serial.println("CSV headers written successfully!");
    }
    Serial.println("CSV file already exists");
  }
}

// void appendCSV(const char *filePath)
// {
//   // Open file to append test measurements
//   File file = SD.open(filePath, FILE_APPEND);

//   if (!file)
//   {
//     Serial.println("Error opening CSV file!");
//     return;
//   }

//   Serial.println("Writing test measurements...");

//   // Test measurement 1
//   file.println("1000,24.5,55.2,1012.4");

//   // Test measurement 2
//   file.println("2000,24.6,55.1,1012.5");

//   // Test measurement 3
//   file.println("3000,24.7,55.3,1012.3");

//   // Close file
//   file.close();

//   Serial.println("Measurements saved successfully!");
//   // -------------------------------------------------
// }

void saveToSd(float t, float h, float p, const char *filePath)
{
  // Open file to append test measurements
  File file = SD.open(filePath, FILE_APPEND);

  if (!file)
  {
    Serial.println("Error opening CSV file!");
    return;
  }

  file.print(getDateTime());
  file.print(",");
  file.print(t, 2);
  file.print(",");
  file.print(h, 2);
  file.print(",");
  file.println(p, 2);

  file.close();

  Serial.println("Measurement saved to SD card.");
}

void i2cScanner()
{
  Serial.println();
  Serial.println("--- I2C SCANNER ---");
  Serial.println("Scanning I2C devices...");

  byte devicesFound = 0;

  // Scan all possible I2C addresses
  for (byte address = 1; address < 127; address++)
  {

    Wire.beginTransmission(address);

    byte error = Wire.endTransmission();

    if (error == 0)
    {
      Serial.print("Device found at address: 0x");

      if (address < 16)
      {
        Serial.print("0");
      }

      Serial.println(address, HEX);

      devicesFound++;
    }
  }

  Serial.println();

  if (devicesFound == 0)
  {
    Serial.println("No I2C devices found.");
  }
  else
  {
    Serial.print("Total devices found: ");
    Serial.println(devicesFound);
  }
}