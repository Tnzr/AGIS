#include <Arduino.h>

#include "agis/controller.hpp"
#include "agis/json.hpp"

namespace {

constexpr uint8_t kPumpPwmPin = 9;
constexpr uint8_t kFanPwmPin = 10;
constexpr uint8_t kFlowPulsePin = 2;
constexpr uint8_t kTemperatureAnalogPin = A0;
constexpr uint8_t kHumidityAnalogPin = A1;
constexpr unsigned long kSampleIntervalMs = 5000;
constexpr float kPulsesPerLitre = 450.0f;

volatile uint32_t flow_pulses = 0;

void flowPulse() {
    ++flow_pulses;
}

class UnoClock final : public agis::IClock {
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

class UnoSensors final : public agis::ISensorInput {
public:
    UnoSensors() {
        pinMode(kFlowPulsePin, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(kFlowPulsePin), flowPulse, RISING);
    }

    agis::SensorSample read() override {
        const unsigned long now = ::millis();
        const unsigned long elapsed = now - last_flow_sample_ms_;
        noInterrupts();
        const uint32_t pulses = flow_pulses;
        flow_pulses = 0;
        interrupts();
        last_flow_sample_ms_ = now;

        agis::SensorSample sample;
        // Bench-harness defaults: 0-5 V mapped to 0-50 C and 0-100% RH.
        // Replace these conversion constants with calibration for the real sensor frontend.
        sample.temperature_c = analogRead(kTemperatureAnalogPin) * 50.0 / 1023.0;
        sample.humidity_percent = analogRead(kHumidityAnalogPin) * 100.0 / 1023.0;
        sample.temperature_valid = true;
        sample.humidity_valid = true;
        if (elapsed > 0) {
            sample.flow_lpm = pulses * 60000.0f / (kPulsesPerLitre * elapsed);
            sample.flow_valid = true;
        }
        return sample;
    }

private:
    unsigned long last_flow_sample_ms_ = 0;
};

class UnoActuators final : public agis::IActuatorOutput {
public:
    UnoActuators() {
        pinMode(kPumpPwmPin, OUTPUT);
        pinMode(kFanPwmPin, OUTPUT);
        write({});
    }

    bool write(const agis::ActuatorCommand &command) override {
        analogWrite(kPumpPwmPin, static_cast<uint8_t>(agis::clamp01(command.pump_duty) * 255.0));
        analogWrite(kFanPwmPin, static_cast<uint8_t>(agis::clamp01(command.fan_duty) * 255.0));
        return true;
    }
};

UnoClock clock_impl;
UnoSensors sensors;
UnoActuators actuators;
agis::NullCommandTransport transport;
agis::GreenhouseController controller(sensors, actuators, clock_impl);
unsigned long last_sample_ms = 0;

}  // namespace

void setup() {
    Serial.begin(115200);
    controller.setNodeIdentity("uno-node-01");
}

void loop() {
    const unsigned long now = millis();
    if (now - last_sample_ms >= kSampleIntervalMs || last_sample_ms == 0) {
        last_sample_ms = now;
        const auto telemetry = controller.step(transport);
        static char telemetry_buffer[512];
        if (agis::telemetryToJson(telemetry, telemetry_buffer, sizeof(telemetry_buffer))) {
            Serial.println(telemetry_buffer);
        }
    }
}
