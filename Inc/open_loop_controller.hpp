#ifndef __OPEN_LOOP_CONTROLLER_HPP
#define __OPEN_LOOP_CONTROLLER_HPP

#include <cmath>
#include "component.hpp"

class Encoder;
class Axis;

class OpenLoopController : public ComponentBase {
public:
    void update(uint32_t timestamp) final;
    void filter_error(int16_t* error, int16_t *filter_error,int n_ticks, int window);
    // Config
    float max_current_ramp_ = INFINITY; // [A/s]
    float max_voltage_ramp_ = INFINITY; // [V/s]
    float max_phase_vel_ramp_ = INFINITY; // [rad/s^2]

    // Inputs
    float target_vel_ = 0.0f;
    float target_current_ = 0.0f;
    float target_voltage_ = 0.0f;
    float initial_phase_ = 0.0f;

    float test_target_current_ = 3.0f;
    int32_t cnt = 0;

    bool wrapped_enabled_ = false; // Enable wrapping of total_distance_ to avoid overflow

    // State/Outputs
    uint32_t timestamp_ = 0;
    OutputPort<float2D> Idq_setpoint_ = {{0.0f, 0.0f}};
    OutputPort<float2D> Vdq_setpoint_ = {{0.0f, 0.0f}};
    OutputPort<float> phase_ = 0.0f;
    OutputPort<float> phase_vel_ = 0.0f;
    OutputPort<float> total_distance_ = 0.0f;
    int16_t q16_phase_ =0;
    int32_t q32_total_distance_ =0;
    float total_distance_wrapped_ = 0.0f; // [turns]
    float last_total_distance_wrapped_ = 0.0f; // [turns]

    int32_t q32_total_distance_no_wrap_ = 0;    // 不卷模的32位总距离
    float total_distance_no_wrap_ = 0.0f;       // 对应的浮点数总距离


    bool enabled_ = false;
    float error_mean_ = 0;
    Axis* axis_ = nullptr; // set by Axis constructor
    int16_t init_gear_pos_ = 0;
};

#endif // __OPEN_LOOP_CONTROLLER_HPP