#include <cassert>
#include <cmath>
#include <iostream>
#include <cstring>
#include <cstdint>

#include "agis/controller.hpp"
#include "agis/json.hpp"

using namespace agis;

class TestClock final : public IClock {
public:
    std::uint64_t millis() override { return now_; }
    void advance() { now_ += 5000; }
private:
    std::uint64_t now_ = 0;
};

class TestPlant final : public ISensorInput, public IActuatorOutput {
public:
    SensorSample read() override {
        flow += 0.35 * ((3.0 * pump) - flow);
        SensorSample sample;
        sample.flow_lpm = flow;
        sample.flow_valid = true;
        sample.temperature_c = 30.0;
        sample.temperature_valid = true;
        sample.humidity_percent = 65.0;
        sample.humidity_valid = true;
        return sample;
    }

    bool write(const ActuatorCommand &command) override {
        pump = command.pump_duty;
        fan = command.fan_duty;
        return true;
    }

    double flow = 0.0;
    double pump = 0.0;
    double fan = 0.0;
};

int main() {
    TestPlant plant;
    TestClock clock;
    NullCommandTransport transport;
    GreenhouseController controller(plant, plant, clock);
    controller.setNodeIdentity("test-node");

    Telemetry last;
    for (int i = 0; i < 40; ++i) {
        last = controller.step(transport);
        clock.advance();
    }
    assert(std::strcmp(last.node_id, "test-node") == 0);
    assert(std::abs(plant.flow - 1.5) < 0.08);
    assert(plant.pump > 0.0);
    assert(plant.fan > 0.0);

    controller.state().mode = ControlMode::SafeOff;
    last = controller.step(transport);
    clock.advance();
    assert(last.control.last_output.pump_duty == 0.0);
    assert(last.control.last_output.fan_duty == 0.0);
    return 0;
}
