#pragma once

#include "agis/hal.hpp"
#include "agis/pid.hpp"
#include "agis/types.hpp"

namespace agis {

class GreenhouseController {
public:
    GreenhouseController(ISensorInput &sensors, IActuatorOutput &actuators, IClock &clock);

    Telemetry step(ICommandTransport &transport);
    ControlState &state() { return state_; }
    void setNodeIdentity(const char *node_id, const char *role = "sensor_actuator_node");

private:
    ActuatorCommand calculateAuto(const SensorSample &sample, double elapsed_seconds);

    ISensorInput &sensors_;
    IActuatorOutput &actuators_;
    IClock &clock_;
    ControlState state_;
    const char *node_id_ = "agis-node";
    const char *role_ = "sensor_actuator_node";
    Pid pump_pid_{0.25, 0.01, 0.0, 0.0, 1.0};
    Pid temperature_fan_pid_{0.08, 0.0, 0.0, 0.0, 1.0};
    Pid humidity_fan_pid_{0.05, 0.0, 0.0, 0.0, 1.0};
    uint64_t last_step_ms_ = 0;
    bool first_step_ = true;
};

}  // namespace agis
