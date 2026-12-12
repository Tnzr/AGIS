#include "agis/json.hpp"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace agis {

namespace {

struct Out {
    Out(char *buffer, size_t capacity) : buf(buffer), cap(capacity) {}

    char *buf;
    size_t cap;
    size_t pos = 0;
    bool overflow = false;

    void append(char c) {
        if (pos + 1 >= cap) {
            overflow = true;
            return;
        }
        buf[pos++] = c;
        buf[pos] = '\0';
    }

    void append(const char *text) {
        while (*text && !overflow) {
            append(*text++);
        }
    }

    void appendEscaped(const char *text) {
        for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p && !overflow; ++p) {
            switch (*p) {
                case '"': append("\\\""); break;
                case '\\': append("\\\\"); break;
                case '\b': append("\\b"); break;
                case '\f': append("\\f"); break;
                case '\n': append("\\n"); break;
                case '\r': append("\\r"); break;
                case '\t': append("\\t"); break;
                default:
                    if (*p < 0x20) {
                        char escaped[7];
                        snprintf(escaped, sizeof(escaped), "\\u%04x", *p);
                        append(escaped);
                    } else {
                        append(static_cast<char>(*p));
                    }
            }
        }
    }

    void appendJsonString(const char *value) {
        append('"');
        appendEscaped(value);
        append('"');
    }

    void appendNumber(double value) {
        // avr-libc printf implementations commonly omit floating-point conversion,
        // so format a fixed three-decimal JSON number without snprintf float support.
        if (!isfinite(value) || value > 900000000000.0 || value < -900000000000.0) {
            append('0');
            return;
        }
        if (value < 0.0) {
            append('-');
            value = -value;
        }
        const uint64_t scaled = static_cast<uint64_t>(value * 1000.0 + 0.5);
        appendUnsigned(scaled / 1000);
        append('.');
        const uint64_t fraction = scaled % 1000;
        if (fraction < 100) append('0');
        if (fraction < 10) append('0');
        appendUnsigned(fraction);
    }

    void appendNumberOrNull(double value, bool valid) {
        if (valid && isfinite(value)) {
            appendNumber(value);
        } else {
            append("null");
        }
    }

    void appendUnsigned(uint64_t value) {
        char digits[20];
        size_t count = 0;
        if (value == 0) {
            append('0');
            return;
        }
        while (value > 0 && count < sizeof(digits)) {
            digits[count++] = static_cast<char>('0' + (value % 10));
            value /= 10;
        }
        while (count > 0) {
            append(digits[--count]);
        }
    }
};

}  // namespace

bool telemetryToJson(const Telemetry &telemetry, char *out, size_t cap) {
    if (out == nullptr || cap == 0) {
        return false;
    }
    out[0] = '\0';
    Out json{out, cap};

    json.append("{\"schema\":"); json.appendJsonString(kTelemetrySchema);
    json.append(",\"node_id\":"); json.appendJsonString(telemetry.node_id);
    json.append(",\"role\":"); json.appendJsonString(telemetry.role);
    json.append(",\"firmware_version\":"); json.appendJsonString(telemetry.firmware_version);
    json.append(",\"timestamp_ms\":"); json.appendUnsigned(telemetry.timestamp_ms);

    json.append(",\"sensors\":{\"temperature_c\":");
    json.appendNumberOrNull(telemetry.sensors.temperature_c, telemetry.sensors.temperature_valid);
    json.append(",\"humidity_percent\":");
    json.appendNumberOrNull(telemetry.sensors.humidity_percent, telemetry.sensors.humidity_valid);
    json.append(",\"flow_lpm\":");
    json.appendNumberOrNull(telemetry.sensors.flow_lpm, telemetry.sensors.flow_valid);
    json.append('}');

    json.append(",\"actuators\":{\"pump_duty\":");
    json.appendNumber(clamp01(telemetry.control.last_output.pump_duty));
    json.append(",\"fan_duty\":");
    json.appendNumber(clamp01(telemetry.control.last_output.fan_duty));
    json.append('}');

    json.append(",\"status\":{\"mode\":"); json.appendJsonString(modeName(telemetry.control.mode));
    json.append(",\"target_flow_lpm\":"); json.appendNumber(telemetry.control.config.target_flow_lpm);
    json.append(",\"target_temperature_c\":"); json.appendNumber(telemetry.control.config.target_temperature_c);
    json.append(",\"target_humidity_percent\":"); json.appendNumber(telemetry.control.config.target_humidity_percent);
    json.append(",\"actuator_output_valid\":"); json.append(telemetry.control.actuator_output_valid ? "true" : "false");
    json.append("}}");

    return !json.overflow;
}

}  // namespace agis
