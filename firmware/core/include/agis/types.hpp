#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

namespace agis {

constexpr const char *kFirmwareVersion = "0.1.0";
constexpr const char *kTelemetrySchema = "agis.telemetry.v1";
constexpr const char *kCommandSchema = "agis.command.v1";

enum class ControlMode {
    Auto,
    Manual,
    SafeOff,
};

struct SensorSample {
    double temperature_c = NAN;
    double humidity_percent = NAN;
    double flow_lpm = NAN;
    bool temperature_valid = false;
    bool humidity_valid = false;
    bool flow_valid = false;
};

struct ActuatorCommand {
    double pump_duty = 0.0;
    double fan_duty = 0.0;
};

struct ControlConfig {
    double target_flow_lpm = 1.5;
    double target_temperature_c = 28.0;
    double target_humidity_percent = 55.0;
};

struct ControlState {
    ControlMode mode = ControlMode::Auto;
    ControlConfig config;
    ActuatorCommand manual_command;
    ActuatorCommand last_output;
    bool actuator_output_valid = false;
};

struct Telemetry {
    const char *node_id = "agis-node";
    const char *role = "sensor_actuator_node";
    const char *firmware_version = kFirmwareVersion;
    uint64_t timestamp_ms = 0;
    SensorSample sensors;
    ControlState control;
};

inline double clamp01(double value) {
    if (!isfinite(value)) {
        return 0.0;
    }
    if (value < 0.0) {
        return 0.0;
    }
    if (value > 1.0) {
        return 1.0;
    }
    return value;
}

inline const char *modeName(ControlMode mode) {
    switch (mode) {
        case ControlMode::Auto:
            return "auto";
        case ControlMode::Manual:
            return "manual";
        case ControlMode::SafeOff:
            return "safe_off";
    }
    return "unknown";
}

inline bool modeFromName(const char *name, ControlMode &mode) {
    if (strcmp(name, "auto") == 0) {
        mode = ControlMode::Auto;
        return true;
    }
    if (strcmp(name, "manual") == 0) {
        mode = ControlMode::Manual;
        return true;
    }
    if (strcmp(name, "safe_off") == 0) {
        mode = ControlMode::SafeOff;
        return true;
    }
    return false;
}

}  // namespace agis
