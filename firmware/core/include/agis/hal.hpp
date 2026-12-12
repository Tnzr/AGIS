#pragma once

#include <stdint.h>

#include "agis/types.hpp"

namespace agis {

class IClock {
public:
    virtual ~IClock() = default;
    virtual uint64_t millis() = 0;
};

class ISensorInput {
public:
    virtual ~ISensorInput() = default;
    virtual SensorSample read() = 0;
};

class IActuatorOutput {
public:
    virtual ~IActuatorOutput() = default;
    virtual bool write(const ActuatorCommand &command) = 0;
};

class ICommandTransport {
public:
    virtual ~ICommandTransport() = default;
    virtual bool publishTelemetry(const Telemetry &telemetry) = 0;
    virtual bool fetchCommand(ControlState &state) = 0;
    virtual void commandApplied(const ControlState &) {}
};

class NullCommandTransport final : public ICommandTransport {
public:
    bool publishTelemetry(const Telemetry &) override { return true; }
    bool fetchCommand(ControlState &) override { return false; }
};

}  // namespace agis
