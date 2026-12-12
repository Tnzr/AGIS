#include "agis/controller.hpp"

namespace agis {

namespace {
double maxDouble(double a, double b) {
    return a > b ? a : b;
}
}  // namespace

GreenhouseController::GreenhouseController(ISensorInput &sensors, IActuatorOutput &actuators, IClock &clock)
    : sensors_(sensors), actuators_(actuators), clock_(clock) {}

void GreenhouseController::setNodeIdentity(const char *node_id, const char *role) {
    node_id_ = node_id;
    role_ = role;
}

ActuatorCommand GreenhouseController::calculateAuto(const SensorSample &sample, double elapsed_seconds) {
    ActuatorCommand output;

    if (sample.flow_valid && state_.config.target_flow_lpm > 0.0) {
        output.pump_duty = clamp01(pump_pid_.step(sample.flow_lpm / state_.config.target_flow_lpm, 1.0, elapsed_seconds));
    } else {
        pump_pid_.reset();
    }

    double fan_duty = 0.0;
    if (sample.temperature_valid) {
        fan_duty = maxDouble(fan_duty,
                             clamp01(temperature_fan_pid_.step(state_.config.target_temperature_c,
                                                               sample.temperature_c,
                                                               elapsed_seconds)));
    }
    if (sample.humidity_valid) {
        fan_duty = maxDouble(fan_duty,
                             clamp01(humidity_fan_pid_.step(state_.config.target_humidity_percent,
                                                            sample.humidity_percent,
                                                            elapsed_seconds)));
    }
    output.fan_duty = fan_duty;
    return output;
}

Telemetry GreenhouseController::step(ICommandTransport &transport) {
    const uint64_t now = clock_.millis();
    double elapsed_seconds = 0.0;
    if (first_step_) {
        elapsed_seconds = 1.0;
    } else if (now >= last_step_ms_) {
        elapsed_seconds = static_cast<double>(now - last_step_ms_) / 1000.0;
    }
    first_step_ = false;
    last_step_ms_ = now;

    transport.fetchCommand(state_);

    const SensorSample sample = sensors_.read();
    ActuatorCommand output;
    if (state_.mode == ControlMode::Auto) {
        output = calculateAuto(sample, elapsed_seconds);
    } else if (state_.mode == ControlMode::Manual) {
        output.pump_duty = clamp01(state_.manual_command.pump_duty);
        output.fan_duty = clamp01(state_.manual_command.fan_duty);
    }

    state_.last_output = output;
    state_.actuator_output_valid = actuators_.write(output);
    transport.commandApplied(state_);

    Telemetry telemetry;
    telemetry.node_id = node_id_;
    telemetry.role = role_;
    telemetry.timestamp_ms = now;
    telemetry.sensors = sample;
    telemetry.control = state_;
    transport.publishTelemetry(telemetry);
    return telemetry;
}

}  // namespace agis
