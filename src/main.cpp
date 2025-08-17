#include <Arduino.h>
#include <TinyGPS++.h>
#include <NimBLEDevice.h>
#include <NimBLEServer.h>
#include <NimBLECharacteristic.h>

// UUIDs matching the Android app
#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

bool deviceConnected = false;

NimBLEServer *pServer = nullptr;
NimBLEService *pService = nullptr;
NimBLECharacteristic *pCharacteristic = nullptr;

class MyServerCallbacks : public NimBLEServerCallbacks
{
  void onConnect(NimBLEServer *pServer)
  {
    deviceConnected = true;
    Serial.println("Client Connected");
  };

  void onDisconnect(NimBLEServer *pServer)
  {
    deviceConnected = false;
    Serial.println("Client Disconnected");
    pServer->startAdvertising();
    Serial.println("Started advertising again!");
  }
};

class MyCharacteristicCallbacks : public NimBLECharacteristicCallbacks
{
public:
  MyCharacteristicCallbacks(TinyGPSPlus *gps)
  {
    m_gps = gps;
  }
  void onRead(NimBLECharacteristic *pCharacteristic)
  {
    Serial.print("Characteristic ");
    Serial.print(pCharacteristic->getUUID().toString().c_str());
    Serial.print(": OnRead, value: ");
    Serial.println(pCharacteristic->getValue().c_str());
  }

  void onWrite(NimBLECharacteristic *pCharacteristic)
  {
    std::string value = pCharacteristic->getValue();
    value.erase(value.begin(), value.begin() + 3);
    value.insert(0, "$");
    value.append("\r\n");

    if (value.length() > 0)
    {
      for (int i = 0; i < value.length(); i++)
      {
        m_gps->encode(value.c_str()[i]);
      }

      Serial.println("Is location valid:");
      Serial.println(m_gps->location.isValid());

      Serial.print("Received Value: ");
      Serial.println(value.c_str());

      if (m_gps->location.isValid())
      {
        Serial.print("Latitude: ");
        Serial.println(m_gps->location.lat(), 6);
        Serial.print("Longitude: ");
        Serial.println(m_gps->location.lng(), 6);
        Serial.print("Date: ");
        Serial.println(m_gps->date.value());
        Serial.print("Time: ");
        Serial.println(m_gps->time.value());

        pCharacteristic->setValue("Location received and is valid");
        pCharacteristic->notify();
      }
    }
  }

private:
  TinyGPSPlus *m_gps;
};

TinyGPSPlus gps;

void setup()
{
  Serial.begin(115200);

  NimBLEDevice::init("ESP32_BLE_Server");

  pServer = NimBLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
      CHARACTERISTIC_UUID,
      NIMBLE_PROPERTY::READ |
          NIMBLE_PROPERTY::WRITE |
          NIMBLE_PROPERTY::NOTIFY);

  pCharacteristic->setCallbacks(new MyCharacteristicCallbacks(&gps));

  pCharacteristic->setValue("Hello from ESP32!");

  pService->start();

  NimBLEAdvertising *pAdvertising = pServer->getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMinPreferred(0x12);

  pAdvertising->start();
  Serial.println("BLE Advertising started. Waiting for a client to connect...");
}

void loop()
{
  // Send a notification every 5 seconds if a device is connected
  if (deviceConnected)
  {
    // static unsigned long lastNotifyTime = 0;
    // if (millis() - lastNotifyTime > 5000)
    // {
    //   lastNotifyTime = millis();
    //   String value = "Time: " + String(millis() / 1000) + "s";
    //   pCharacteristic->setValue(value.c_str());
    //   pCharacteristic->notify();
    //   Serial.println("Notified: " + value);
    // }
  }
  // const char *testSentence = "$GPGGA,230535.92,0549.637,S,03522.755,W,1,05,0.9,545.4,M,46.9,M,,*66\r\n";

  // for (int i = 0; i < strlen(testSentence); i++)
  // {
  //   gps.encode(testSentence[i]);
  // }
  // if (gps.location.isUpdated())
  // {
  //   Serial.print("Latitude: ");
  //   Serial.println(gps.location.lat(), 6);
  //   Serial.print("Longitude: ");
  //   Serial.println(gps.location.lng(), 6);
  //   Serial.print("Time: ");
  //   Serial.println(gps.time.value());
  // }
  // delay(1000);
}
