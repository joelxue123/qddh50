#ifndef __FOC_HPP
#define __FOC_HPP

#include "user_int.hpp"
#include "interfaces.hpp"
#include <cstdint>  // Add this for uint32_t
#include "component.hpp"
#include "phase_control_law.hpp"


class Motor;
/**
 * @brief Field oriented controller.
 * 
 * This controller can run in either current control mode or voltage control
 * mode.
 */
class FieldOrientedController: public AlphaBetaFrameController, public ComponentBase {

public:

    void update(uint32_t timestamp) final;

    void reset() final;
    
    ODriveIntf::MotorIntf::Error on_measurement(
            std::optional<float> vbus_voltage,
            std::optional<float2D> Ialpha_beta,
            uint32_t input_timestamp) final;

    ODriveIntf::MotorIntf::Error get_alpha_beta_output(
            uint32_t output_timestamp,
            std::optional<float2D>* mod_alpha_beta,
            std::optional<float>* ibus) final;

    float calculate_linear_compensation_factor(float sector_angle_deg);
    void abc_sign_calculation(float phase , float *a, float *b, float *c);
    float luenberger_observer();
    float load_luenberger_observer();
    float simple_linear_load_compensation(float abs_phase_vel);
    // Config - these values are set while this controller is inactive
    std::optional<float2D> pi_gains_; // [V/A, V/As] should be auto set after resistance and inductance measurement
    float I_measured_report_filter_k_ = 0.1f;

    // Inputs
    bool enable_current_control_src_ = false;
    InputPort<float2D> Idq_setpoint_src_;
    InputPort<float2D> Vdq_setpoint_src_;
    InputPort<float> phase_src_;
    InputPort<float> phase_vel_src_;

    int32_t *phase_src_q32_ = nullptr; // [rad] pointer to the phase value in Q31 format, used for the phase compensation
    int32_t phase_q32_ = 0;


    // These values are set atomically by the update() function and read by the
    // calculate() function in an interrupt context.
    uint32_t ctrl_timestamp_; // [HCLK ticks]
    bool enable_current_control_ = false; // true: FOC runs in current control mode using I{dq}_setpoint, false: FOC runs in voltage control mode using V{dq}_setpoint
    std::optional<float2D> Idq_setpoint_; // [A] only used if enable_current_control_ == true
    std::optional<float2D> Vdq_setpoint_; // [V] feed-forward voltage term (or standalone setpoint if enable_current_control_ == false)

    int16_t q_Idq_setpoint_[2]; // [A] only used if enable_current_control_ == true
    int16_t q_Vdq_setpoint_[2]; // [V] feed-forward voltage term (or standalone setpoint if enable_current_control_ == false)

    std::optional<float> phase_; // [rad]
    std::optional<float> phase_vel_; // [rad/s]


    float mod_d;
    float mod_q;
    float new_sqrt_qd_v_;

    int16_t q_phase_; // [rad]
    int16_t q_phase_vel_; // [rad/s]

    // These values (or some of them) are updated inside on_measurement() and get_alpha_beta_output()
    uint32_t i_timestamp_;
    std::optional<float> vbus_voltage_measured_; // [V]
    std::optional<float2D> Ialpha_beta_measured_; // [A, A]
    float Id_measured_; // [A]
    float Iq_measured_; // [A]
    float Id_measured_filter_ = 0.0f; // [A] - filtered d-axis current
    float Iq_measured_filter_ = 0.0f; // [A]
    float Iq_measured_filter2_ = 0.0f; // [A]

    int16_t q_iq_measured_; // [A]
    int16_t q_id_measured_; // [A]
    float v_current_control_integral_d_ = 0.0f; // [V]
    float v_current_control_integral_q_ = 0.0f; // [V]
    //float mod_to_V_ = 0.0f;
    //float mod_d_ = 0.0f;
    //float mod_q_ = 0.0f;
    //float ibus_ = 0.0f;
    float final_v_alpha_ = 0.0f; // [V]
    float final_v_beta_ = 0.0f; // [V]
    float final_v_d_ = 0.0f; // [V]
    float final_v_q_ = 0.0f; // [V]
    float power_ = 0.0f; // [W] dot product of Vdq and Idq

    float dec_bemf_ = 0;
    float dec_vq_ = 0;
    float dec_vd_ = 0;
    Motor *motor_ = nullptr;


    bool enable_flux_weakening_ = true; // If true then the controller will apply flux weakening to the motor
    bool enable_torque_mode_ = false;

    // Flux weakening
   float kp_fw_ = 0.2f;
   float ki_fw_ = 120.f;
   float demag_current_limit_ = -4.f;
   float nominal_current_sq_ = 35 * 35; // [A^2] - the current squared at which the flux weakening starts
   float integral_fw_ = 0.0f; // [A] - the integral of the flux weakening current
   float id_offset_ = 0.0f;
   bool fw_active_ = false; // If true then the flux weakening is active
   float foc_id_setpoint_ = 0.0f; // [A] - the setpoint for the d-axis current in flux weakening mode

   float voltage_target_filter_ = 0;
   float voltage_amplitude_filter_ = 0;

   float elec_angle_ =0;
   float Tor_load_ = 0;
   float phase1_ = 0;
   float phase_error_ = 0;
   float iq_ = 0;
   float id_ = 0;

    static constexpr float sqrt3_by_2 = 0.86602540378f;
    // 电压调制相关常量
    static constexpr float MAX_MODULATION = 0.8f;  // ≈ 0.995
    static constexpr float SQUARE_LIMIT = MAX_MODULATION * MAX_MODULATION;
    
    // Vd优先分配策略的常量
    static constexpr float MAX_VD_RATIO = 0.2f;  // 60%给Vd，比0.3f更合理
    static constexpr float MAX_VD = MAX_MODULATION * MAX_VD_RATIO;
    static constexpr float MAX_VD_SQUARE = MAX_VD * MAX_VD;


        // 观测器状态向量: [i_d, i_q, e_d, e_q]^T
    struct ObserverState {
        float Ialpha_hat = 0.0f;        // d轴电流估计
        float Ibeta_hat = 0.0f;        // q轴电流估计
        float Ealpha_hat = 0.0f;        // d轴扩展状态（反电动势/扰动）
        float Ebeta_hat = 0.0f;        // q轴扩展状态（反电动势/扰动）
    };
    ObserverState state_;
    bool observer_initialized = false;


};

#endif // __FOC_HPP