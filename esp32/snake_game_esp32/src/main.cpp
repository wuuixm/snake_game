#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "esp_mac.h"

// BLE UART 桥接：PC <-> ESP32 <-> STM32
// Nordic UART Service UUIDs
#define SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E" // PC -> ESP32
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E" // ESP32 -> PC

BLEServer *pServer = nullptr;
BLECharacteristic *pTxCharacteristic = nullptr;
bool deviceConnected = false;

// PC 发送数据给 ESP32 的回调 (如果有需要控制 STM32 的指令)
class MyCharacteristicCallbacks : public BLECharacteristicCallbacks
{
    void onWrite(BLECharacteristic *pCharacteristic)
    {
        std::string value = pCharacteristic->getValue();
        if (value.length() > 0)
        {
            // 直接转发原始字节流给 STM32
            Serial2.write((uint8_t *)value.data(), value.length());
        }
    }
};

// 连接状态回调
class MyServerCallbacks : public BLEServerCallbacks
{
    void onConnect(BLEServer *pServer)
    {
        deviceConnected = true;
        Serial.println(">>> PC已连接");
    }

    void onDisconnect(BLEServer *pServer)
    {
        deviceConnected = false;
        Serial.println(">>> PC已断开 - 重新广播");
        pServer->getAdvertising()->start();
    }
};

void setup()
{
    Serial.begin(115200);

    // 初始化与 STM32 通信的串口 (RX=16, TX=17)
    // 注意：请确保 STM32 的 TX 接 ESP32 的 16，STM32 的 RX 接 ESP32 的 17
    Serial2.begin(115200, SERIAL_8N1, 16, 17);

    // 根据 MAC 地址生成唯一的设备名
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT);
    char deviceName[32];
    snprintf(deviceName, sizeof(deviceName), "Snake_Pad_%02X%02X", mac[4], mac[5]);

    BLEDevice::init(deviceName);
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService *pService = pServer->createService(SERVICE_UUID);

    // TX 特征：用于向 PC 推送数据 (Notify)
    pTxCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID_TX,
        BLECharacteristic::PROPERTY_NOTIFY);
    pTxCharacteristic->addDescriptor(new BLE2902());

    // RX 特征：用于接收 PC 的指令 (Write)
    BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID_RX,
        BLECharacteristic::PROPERTY_WRITE);
    pRxCharacteristic->setCallbacks(new MyCharacteristicCallbacks());

    pService->start();

    // 开始广播
    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->start();

    Serial.printf("BLE 已就绪，设备名: %s\n", deviceName);
}

void loop()
{
    // 只有在连接状态且串口有足够 3 字节数据时才处理
    if (deviceConnected && Serial2.available() >= 3)
    {

        // 检查起始字节是否为 0xFF
        if (Serial2.peek() == 0xFF)
        {
            uint8_t packet[3];
            Serial2.readBytes(packet, 3); // 读取完整的 3 字节协议包

            // 协议：0xFF | Type | Payload。当前 Type/负载由 STM32 定义

            // 发送给 PC
            pTxCharacteristic->setValue(packet, 3);
            pTxCharacteristic->notify();

            // 调试打印 (可选，发布时可注释掉以提高性能)
            Serial.printf("转发包: Type=0x%02X, Data=0x%02X\n", packet[1], packet[2]);
        }
        else
        {
            // 如果不是 0xFF，说明对齐错误，丢弃 1 字节并继续找 0xFF
            Serial2.read();
        }
    }

    // 极小延迟防止看门狗复位并保持高响应速度
    delay(1);
}