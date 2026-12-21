#include <Arduino.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <HTTPClient.h>
#include <WiFi.h>

#include <memory>

#include "agis/controller.hpp"
#include "agis/json.hpp"

#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif
#ifndef EDGE_HOST
#define EDGE_HOST ""
#endif
#ifndef NODE_ID
#define NODE_ID "esp32-node-01"
#endif
#ifndef EDGE_TOKEN
#define EDGE_TOKEN ""
#endif

namespace {

constexpr uint8_t kPumpPin = 5;
constexpr uint8_t kFanPin = 14;
constexpr uint8_t kFanSupplyPin = 27;
constexpr uint8_t kDhtPin = 4;
constexpr uint8_t kWaterFlowPin = 18;
constexpr uint8_t kPumpChannel = 0;
constexpr uint8_t kFanChannel = 2;
constexpr unsigned long kSampleIntervalMs = 5000;
constexpr float kPulsesPerLitre = 450.0f;

class ArduinoClock final : public agis::IClock {
public:
    uint64_t millis() override {
        const uint32_t current = ::millis();
        if (current < last_ms_) {
            ++rollovers_;
        }
        last_ms_ = current;
        return (static_cast<uint64_t>(rollovers_) << 32) | current;
    }

private:
    uint32_t last_ms_ = 0;
    uint32_t rollovers_ = 0;
};

class Esp32Sensors final : public agis::ISensorInput {
public:
    Esp32Sensors() : dht_(kDhtPin, DHT11) {
        dht_.begin();
        pinMode(kWaterFlowPin, INPUT);
        attachInterruptArg(digitalPinToInterrupt(kWaterFlowPin), pulseTick, this, RISING);
    }

    agis::SensorSample read() override {
        const unsigned long now = ::millis();
        const unsigned long elapsed = now - last_flow_sample_ms_;
        uint32_t pulses = 0;
        portENTER_CRITICAL(&flow_lock_);
        pulses = pulses_;
        pulses_ = 0;
        portEXIT_CRITICAL(&flow_lock_);
        last_flow_sample_ms_ = now;

        agis::SensorSample sample;
        sample.temperature_c = dht_.readTemperature();
        sample.humidity_percent = dht_.readHumidity();
        sample.temperature_valid = std::isfinite(sample.temperature_c);
        sample.humidity_valid = std::isfinite(sample.humidity_percent);
        if (elapsed > 0) {
            sample.flow_lpm = pulses * 60000.0f / (kPulsesPerLitre * elapsed);
            sample.flow_valid = true;
        }
        return sample;
    }

private:
    static void IRAM_ATTR pulseTick(void *arg) {
        auto *self = static_cast<Esp32Sensors *>(arg);
        portENTER_CRITICAL_ISR(&self->flow_lock_);
        ++self->pulses_;
        portEXIT_CRITICAL_ISR(&self->flow_lock_);
    }

    DHT dht_;
    portMUX_TYPE flow_lock_ = portMUX_INITIALIZER_UNLOCKED;
    volatile uint32_t pulses_ = 0;
    unsigned long last_flow_sample_ms_ = 0;
};

class Esp32Actuators final : public agis::IActuatorOutput {
public:
    Esp32Actuators() {
        ledcSetup(kPumpChannel, 1000, 8);
        ledcSetup(kFanChannel, 25000, 8);
        ledcAttachPin(kPumpPin, kPumpChannel);
        ledcAttachPin(kFanPin, kFanChannel);
        pinMode(kFanSupplyPin, OUTPUT);
        digitalWrite(kFanSupplyPin, HIGH);
        write({});
    }

    bool write(const agis::ActuatorCommand &command) override {
        ledcWrite(kPumpChannel, static_cast<uint8_t>(agis::clamp01(command.pump_duty) * 255.0));
        ledcWrite(kFanChannel, static_cast<uint8_t>(agis::clamp01(command.fan_duty) * 255.0));
        return true;
    }
};

String telemetryJson(const agis::Telemetry &telemetry) {
    static char buffer[1024];
    if (!agis::telemetryToJson(telemetry, buffer, sizeof(buffer))) {
        return String();
    }
    return String(buffer);
}

class Esp32HttpTransport final : public agis::ICommandTransport {
public:
    explicit Esp32HttpTransport(String base_url) : base_url_(std::move(base_url)) {}

    bool publishTelemetry(const agis::Telemetry &telemetry) override {
        if (WiFi.status() != WL_CONNECTED || base_url_.isEmpty()) {
            return false;
        }
        HTTPClient http;
        http.begin(base_url_ + "/api/v1/telemetry");
        http.addHeader("Content-Type", "application/json");
        if (strlen(EDGE_TOKEN) > 0) {
            http.addHeader("Authorization", String("Bearer ") + EDGE_TOKEN);
        }
        const auto body = telemetryJson(telemetry);
        const int status = http.POST(body);
        http.end();
        return status >= 200 && status < 300;
    }

    bool fetchCommand(agis::ControlState &state) override {
        if (WiFi.status() != WL_CONNECTED || base_url_.isEmpty()) {
            return false;
        }
        HTTPClient http;
        http.begin(base_url_ + "/api/v1/commands/pending?node_id=" + NODE_ID);
        if (strlen(EDGE_TOKEN) > 0) {
            http.addHeader("Authorization", String("Bearer ") + EDGE_TOKEN);
        }
        const int status = http.GET();
        if (status != 200) {
            http.end();
            return false;
        }
        JsonDocument doc;
        if (deserializeJson(doc, http.getString())) {
            http.end();
            return false;
        }
        http.end();

        bool changed = false;
        if (doc["target_flow_lpm"].is<double>()) {
            state.config.target_flow_lpm = doc["target_flow_lpm"].as<double>();
            changed = true;
        }
        if (doc["target_temperature_c"].is<double>()) {
            state.config.target_temperature_c = doc["target_temperature_c"].as<double>();
            changed = true;
        }
        if (doc["target_humidity_percent"].is<double>()) {
            state.config.target_humidity_percent = doc["target_humidity_percent"].as<double>();
            changed = true;
        }
        if (doc["mode"].is<const char *>()) {
            agis::ControlMode mode;
            if (agis::modeFromName(doc["mode"].as<const char *>(), mode)) {
                state.mode = mode;
                changed = true;
            }
        }
        if (doc["manual"]["pump_duty"].is<double>()) {
            state.manual_command.pump_duty = agis::clamp01(doc["manual"]["pump_duty"].as<double>());
            changed = true;
        }
        if (doc["manual"]["fan_duty"].is<double>()) {
            state.manual_command.fan_duty = agis::clamp01(doc["manual"]["fan_duty"].as<double>());
            changed = true;
        }
        if (changed && doc["command_id"].is<int>()) {
            pending_command_id_ = doc["command_id"].as<int>();
        }
        return changed;
    }

    void commandApplied(const agis::ControlState &) override {
        if (pending_command_id_ < 0) {
            return;
        }
        HTTPClient ack_http;
        ack_http.begin(base_url_ + "/api/v1/commands/" + String(pending_command_id_) + "/ack");
        ack_http.addHeader("Content-Type", "application/json");
        if (strlen(EDGE_TOKEN) > 0) {
            ack_http.addHeader("Authorization", String("Bearer ") + EDGE_TOKEN);
        }
        ack_http.POST("{}");
        ack_http.end();
        pending_command_id_ = -1;
    }

private:
    String base_url_;
    int pending_command_id_ = -1;
};

ArduinoClock clock_impl;
Esp32Sensors sensors;
Esp32Actuators actuators;
agis::GreenhouseController controller(sensors, actuators, clock_impl);
std::unique_ptr<agis::ICommandTransport> transport;
unsigned long last_sample_ms = 0;

}  // namespace

void setup() {
    Serial.begin(115200);
    controller.setNodeIdentity(NODE_ID);

    if (strlen(WIFI_SSID) > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    if (strlen(EDGE_HOST) > 0) {
        transport.reset(new Esp32HttpTransport(EDGE_HOST));
    } else {
        transport.reset(new agis::NullCommandTransport());
    }
}

void loop() {
    const unsigned long now = millis();
    if (now - last_sample_ms >= kSampleIntervalMs || last_sample_ms == 0) {
        last_sample_ms = now;
        const auto telemetry = controller.step(*transport);
        Serial.println(telemetryJson(telemetry));
    }
    delay(20);
}
