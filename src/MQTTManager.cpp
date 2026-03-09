#include "MQTTManager.h"
#include <ArduinoJson.h>
MQTTManager MQTT;
MQTTManager* MQTTManager::_instance = nullptr;
MQTTManager::MQTTManager() : _client(_wifiClient), _reconnectCount(0), _lastReconnectAttempt(0), _lastStatusPublish(0) { _instance = this; }
void MQTTManager::begin() {
    _wifiClient.setInsecure();
    _client.setServer(MQTT_HOST, MQTT_PORT);
    _client.setKeepAlive(MQTT_KEEPALIVE);
    _client.setBufferSize(1024);
    _client.setCallback(_messageCallback);
    Serial.println(F("[MQTT] Manager initialised"));
}
bool MQTTManager::_connect() {
    String lwtPayload = "{\"status\":\"offline\",\"device\":\"" DEVICE_ID "\"}";
    bool ok = _client.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS, TOPIC_STATUS, MQTT_QOS, true, lwtPayload.c_str());
    if (ok) { _reconnectCount++; Serial.println(F("[MQTT] Connected")); _client.subscribe(TOPIC_CMD, MQTT_QOS); publishStatus(); }
    else { Serial.printf("[MQTT] Failed rc=%d\n", _client.state()); }
    return ok;
}
void MQTTManager::loop() {
    if (!_client.connected()) {
        uint32_t now = millis();
        if (now - _lastReconnectAttempt >= WIFI_RECONNECT_MS) { _lastReconnectAttempt = now; _connect(); }
    } else {
        _client.loop();
        if (millis() - _lastStatusPublish >= 60000) { publishStatus(); _lastStatusPublish = millis(); }
    }
}
bool MQTTManager::publishTelemetry(SensorReading_t& r, AnalyticsResult_t& a) {
    if (!_client.connected()) return false;
    StaticJsonDocument<512> doc;
    doc["device"] = DEVICE_ID; doc["location"] = DEVICE_LOCATION; doc["fw"] = FIRMWARE_VERSION;
    doc["ts"] = r.timestamp; doc["uptime"] = millis()/1000;
    JsonObject s = doc.createNestedObject("sensor");
    s["temp"] = serialized(String(r.temperature,2)); s["hum"] = serialized(String(r.humidity,2)); s["hi"] = serialized(String(r.heatIndex,2));
    JsonObject an = doc.createNestedObject("analytics");
    an["tempMA"] = serialized(String(a.tempMA,2)); an["humMA"] = serialized(String(a.humMA,2));
    an["tempTrend"] = serialized(String(a.tempTrend,3)); an["humTrend"] = serialized(String(a.humTrend,3));
    an["tempZ"] = serialized(String(a.tempZScore,2)); an["humZ"] = serialized(String(a.humZScore,2));
    an["anomaly"] = a.anomalyLevel;
    char payload[512]; serializeJson(doc, payload);
    return _client.publish(TOPIC_TELEMETRY, payload, false);
}
bool MQTTManager::publishAlert(const char* msg, AnomalyLevel_t level) {
    if (!_client.connected()) return false;
    StaticJsonDocument<256> doc;
    doc["device"] = DEVICE_ID; doc["level"] = (level==ANOMALY_CRITICAL)?"CRITICAL":"WARNING";
    doc["msg"] = msg; doc["ts"] = millis()/1000;
    char payload[256]; serializeJson(doc, payload);
    return _client.publish(TOPIC_ALERT, payload, false);
}
bool MQTTManager::publishStatus() {
    if (!_client.connected()) return false;
    StaticJsonDocument<256> doc;
    doc["status"] = "online"; doc["device"] = DEVICE_ID; doc["fw"] = FIRMWARE_VERSION;
    doc["uptime"] = millis()/1000; doc["heap"] = ESP.getFreeHeap(); doc["rssi"] = WiFi.RSSI();
    char payload[256]; serializeJson(doc, payload);
    _lastStatusPublish = millis();
    return _client.publish(TOPIC_STATUS, payload, true);
}
bool MQTTManager::isConnected() { return _client.connected(); }
uint32_t MQTTManager::getReconnectCount() { return _reconnectCount; }
void MQTTManager::_messageCallback(char* topic, byte* payload, unsigned int length) { if (_instance) _instance->_onMessage(topic, payload, length); }
void MQTTManager::_onMessage(char* topic, byte* payload, unsigned int length) {
    char msg[length+1]; memcpy(msg,payload,length); msg[length]='\0';
    Serial.printf("[MQTT] Received [%s]: %s\n", topic, msg);
}
