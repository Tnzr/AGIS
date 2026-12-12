#pragma once

namespace agis {

class Pid {
public:
    Pid(double kp, double ki, double kd, double min_output, double max_output);

    double step(double measurement, double target, double elapsed_seconds);
    void reset();

private:
    double kp_;
    double ki_;
    double kd_;
    double min_output_;
    double max_output_;
    double error_ = 0.0;
    double integral_ = 0.0;
    bool has_previous_error_ = false;
};

}  // namespace agis
