#include "agis/pid.hpp"

#include <math.h>

namespace agis {

namespace {
double clamp(double value, double min_value, double max_value) {
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}
}  // namespace

Pid::Pid(double kp, double ki, double kd, double min_output, double max_output)
    : kp_(kp), ki_(ki), kd_(kd), min_output_(min_output), max_output_(max_output) {}

void Pid::reset() {
    error_ = 0.0;
    integral_ = 0.0;
    has_previous_error_ = false;
}

double Pid::step(double measurement, double target, double elapsed_seconds) {
    if (!isfinite(measurement) || !isfinite(target) || elapsed_seconds <= 0.0) {
        reset();
        return 0.0;
    }

    const double error = target - measurement;
    const double derivative = has_previous_error_ ? (error - error_) / elapsed_seconds : 0.0;
    const double candidate_integral = integral_ + error * elapsed_seconds;
    const double output = kp_ * error + ki_ * candidate_integral + kd_ * derivative;
    const double clamped = clamp(output, min_output_, max_output_);

    if ((output <= max_output_ || error < 0.0) && (output >= min_output_ || error > 0.0)) {
        integral_ = candidate_integral;
    }
    error_ = error;
    has_previous_error_ = true;
    return clamped;
}

}  // namespace agis
