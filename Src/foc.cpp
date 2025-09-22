
#include "interfaces.hpp"
#include "foc.hpp"
#include "low_level.h"
#include "utils.hpp"
#include "main.h"
#include "motor.hpp"
#include "mc_math.h"
#include "axis.hpp"
#include "encoder.hpp"
#include "thermistor.hpp"

float Tor_load_array[256] = {563.5816666666667, 503.7142857142857, 475.3809523809524, 403.74603174603175, 325.9571428571429, 319.5238095238095, 526.1904761904761, 692.5873015873017, 656.1285714285715, 595.5873015873017, 502.7619047619048, 426.04761904761904, 418.2857142857142, 305.1269841269841, 287.57142857142856, 326.41269841269843, 572.9571428571428, 761.4126984126983, 803.936507936508, 614.4920634920635, 596.4142857142856, 553.3174603174602, 515.984126984127, 359.8412698412699, 278.26984126984127, 332.4714285714286, 566.5873015873016, 671.0, 732.0793650793651, 559.2714285714286, 525.9365079365078, 462.44444444444446, 392.8412698412698, 261.42857142857144, 263.5238095238095, 358.3333333333333, 581.8730158730158, 663.5, 694.4126984126983, 518.4603174603175, 539.3650793650793, 446.4857142857143, 379.015873015873, 278.4285714285714, 248.23809523809527, 311.07936507936506, 553.3285714285714, 732.7142857142858, 777.3650793650794, 525.9047619047619, 571.4857142857143, 490.04761904761904, 443.6825396825397, 317.7142857142857, 214.6142857142857, 319.8888888888889, 563.8730158730158, 765.3174603174602, 661.5857142857143, 481.1111111111111, 523.6507936507937, 471.47619047619054, 350.52857142857147, 285.76190476190476, 241.58730158730157, 421.8730158730159, 640.6031746031746, 761.3571428571429, 650.1746031746032, 511.66666666666674, 549.9206349206348, 511.32857142857137, 340.4761904761905, 259.99999999999994, 242.74603174603175, 393.3, 589.5396825396825, 723.7142857142858, 671.8571428571429, 512.0714285714287, 511.19047619047626, 476.34920634920644, 348.0317460317461, 331.37142857142857, 286.0, 486.2539682539683, 641.1587301587302, 747.1428571428571, 674.6142857142856, 525.0793650793652, 479.2857142857144, 416.79365079365084, 328.0714285714286, 308.60317460317464, 272.3809523809524, 406.1587301587301, 604.2857142857143, 720.8253968253969, 760.1111111111111, 685.7777777777778, 555.9428571428571, 571.3809523809524, 443.30158730158735, 404.93650793650795, 355.9428571428572, 532.4285714285713, 666.063492063492, 757.3809523809524, 641.7301587301587, 514.9999999999999, 475.0317460317461, 429.1428571428571, 378.3015873015873, 314.1285714285715, 419.25396825396825, 624.4761904761904, 694.4761904761905, 730.5714285714287, 647.8730158730158, 586.6031746031745, 491.4126984126985, 438.4857142857142, 393.8095238095238, 360.015873015873, 355.7936507936508, 545.3285714285714, 610.5714285714286, 671.4285714285714, 580.984126984127, 633.063492063492, 524.9857142857143, 383.95238095238096, 372.31746031746036, 397.4285714285714, 412.8142857142857, 625.8095238095237, 651.7777777777778, 680.5079365079365, 666.9285714285714, 599.952380952381, 487.0317460317461, 345.17460317460313, 387.0, 366.1587301587301, 429.09523809523813, 543.9523809523811, 604.5571428571428, 640.9841269841271, 602.8888888888889, 564.1587301587301, 474.04761904761904, 363.2, 410.31746031746036, 420.5555555555555, 613.1111111111111, 692.6285714285715, 789.5714285714287, 620.9999999999999, 592.2380952380952, 567.1428571428571, 460.96825396825403, 382.87301587301585, 379.66666666666663, 465.22857142857146, 647.5873015873017, 646.9206349206349, 605.5396825396825, 568.5857142857143, 562.015873015873, 602.1587301587301, 459.31746031746036, 380.77777777777777, 415.65714285714284, 535.031746031746, 634.5238095238095, 696.936507936508, 635.6571428571428, 616.7777777777778, 617.8888888888888, 620.5079365079365, 400.95714285714286, 362.031746031746, 385.3492063492064, 564.2698412698413, 710.5571428571428, 750.7460317460317, 640.2857142857142, 567.1111111111111, 532.9285714285713, 512.4761904761905, 391.984126984127, 340.93650793650795, 370.1587301587301, 559.8857142857142, 667.6190476190476, 633.8412698412699, 529.031746031746, 513.8285714285714, 491.77777777777777, 520.7936507936508, 390.4285714285714, 311.4571428571429, 343.2698412698412, 586.952380952381, 717.984126984127, 623.6714285714286, 490.3492063492063, 512.2857142857142, 487.77777777777777, 421.9428571428572, 378.19047619047615, 330.8095238095238, 477.42857142857144, 692.6507936507937, 742.2428571428571, 705.015873015873, 536.8253968253969, 557.968253968254, 534.5142857142857, 484.31746031746036, 400.5238095238095, 354.7142857142857, 354.8714285714286, 558.5873015873017, 654.1904761904761, 722.3492063492063, 544.5428571428572, 493.7460317460317, 443.12698412698415, 449.6666666666667, 394.0571428571428, 330.25396825396825, 359.6507936507937, 583.7619047619049, 705.3015873015873, 765.1, 621.968253968254, 617.3174603174602, 544.7936507936508, 555.9857142857143, 453.5714285714286, 371.1111111111111, 454.8095238095238, 649.5285714285715, 737.5079365079365, 618.6666666666667, 520.5873015873017, 524.4142857142856, 416.4761904761904, 353.6031746031746, 319.3809523809524, 320.5857142857143, 513.6349206349207, 698.3650793650794, 740.6507936507937, 734.1100529100529};

ODriveIntf::MotorIntf::Error AlphaBetaFrameController::on_measurement(
            std::optional<float> vbus_voltage,
            std::optional<std::array<float, 3>> currents,
            uint32_t input_timestamp) {

    std::optional<float2D> Ialpha_beta;
    
    if (currents.has_value()) {
        // Clarke transform
        Ialpha_beta = {
            (*currents)[0],
            one_by_sqrt3 * ((*currents)[1] - (*currents)[2])
        };
    }
    
    return on_measurement(vbus_voltage, Ialpha_beta, input_timestamp);
}

ODriveIntf::MotorIntf::Error AlphaBetaFrameController::get_output(
            uint32_t output_timestamp, float (&pwm_timings)[3],
            std::optional<float>* ibus,uint8_t *sector) {
    std::optional<float2D> mod_alpha_beta;
    ODriveIntf::MotorIntf::Error status = get_alpha_beta_output(output_timestamp, &mod_alpha_beta, ibus);
    
    if (status != ODriveIntf::MotorIntf::ERROR_NONE) {
        return status;
    } else if (!mod_alpha_beta.has_value() || is_nan(mod_alpha_beta->first) || is_nan(mod_alpha_beta->second)) {
        return ODriveIntf::MotorIntf::Error::ERROR_MODULATION_IS_NAN;
    }

    float tA, tB, tC;
    uint8_t local_sector  = 5;
    if (SVM(mod_alpha_beta->first, mod_alpha_beta->second, &tA, &tB, &tC,&local_sector) != 0)
    {
        return ODriveIntf::MotorIntf::Error::ERROR_MODULATION_MAGNITUDE;
    }
    *sector = local_sector;    


    pwm_timings[0] = tA;
    pwm_timings[1] = tB;
    pwm_timings[2] = tC;


    return ODriveIntf::MotorIntf::ERROR_NONE;
}

void FieldOrientedController::reset() {
    v_current_control_integral_d_ = 0.0f;
    v_current_control_integral_q_ = 0.0f;
    vbus_voltage_measured_ = std::nullopt;
    Ialpha_beta_measured_ = std::nullopt;

    q_iq_measured_ = 0;
    q_id_measured_ = 0;

    power_ = 0.0f;
}

ODriveIntf::MotorIntf::Error FieldOrientedController::on_measurement(
        std::optional<float> vbus_voltage, std::optional<float2D> Ialpha_beta,
        uint32_t input_timestamp) {
    // Store the measurements for later processing.
    i_timestamp_ = input_timestamp;
    vbus_voltage_measured_ = vbus_voltage;
    Ialpha_beta_measured_ = Ialpha_beta;

    return ODriveIntf::MotorIntf::ERROR_NONE;
}



float FieldOrientedController::luenberger_observer(void) {

    static float z_alpha = 0.0f;  // α轴内部状态
    static float z_beta = 0.0f;   // β轴内部状态

// 根据AN2590文档的电机参数
    float Rs = motor_->config_.phase_resistance;     // 定子电阻 (Ω)
    float Ls = motor_->config_.phase_inductance;     // 定子电感 (H)
    float Tc = current_meas_period;                  // 计算周期 (s)
    float h = 0.6f;                                  // 观测器增益 (0 < h < 1)
    float omega_elec = 0.0f;                         // 电气角速度 (rad/s)
    
    // 获取电气角速度
    if (phase_vel_.has_value()) {
        omega_elec = *phase_vel_ ;  // 
    }
    
    // ✅ 根据AN2590 Equation 1.4 实现观测器
    // z_α(n+1) = (1-h)z_α(n) + (hLs/Tc - Rs)i_α(n) + hv_α(n) - ωTci_β(n)
    // z_β(n+1) = (1-h)z_β(n) + (hLs/Tc - Rs)i_β(n) + hv_β(n) + ωTci_α(n)
    
    float coefficient = h * Ls / Tc - Rs;  // 计算系数 (hLs/Tc - Rs)
    float omega_Tc = omega_elec * Tc;       // ωTc项
    

    auto [Ialpha_measured, Ibeta_measured] = *Ialpha_beta_measured_;

    float z_alpha_new = (1.0f - h) * z_alpha 
                       + coefficient * (h*Ialpha_measured  - omega_Tc* Ibeta_measured)
                       + h * final_v_alpha_ 
                       - omega_Tc * final_v_beta_;
    
    float z_beta_new = (1.0f - h) * z_beta 
                      + coefficient * (h*Ibeta_measured + omega_Tc * Ialpha_measured)
                      + h * final_v_beta_ 
                      + omega_Tc * final_v_alpha_;
    
    // 更新观测器状态
    z_alpha = z_alpha_new;
    z_beta = z_beta_new;

        // ✅ 根据AN2590 Equation 1.5 计算估计的反电动势
    // e_α(n) = z_α(n) - hLs/Tc * i_α(n) + ωLs * i_β(n)
    // e_β(n) = z_β(n) - hLs/Tc * i_β(n) - ωLs * i_α(n)
    
    float hLs_Tc = h * Ls / Tc;
    float omegaLs = omega_elec * Ls;
    
    float estimated_bemf_alpha = z_alpha - hLs_Tc * Ialpha_measured + omegaLs * Ibeta_measured;
    float estimated_bemf_beta = z_beta - hLs_Tc * Ibeta_measured - omegaLs * Ialpha_measured;
    
    // 将结果存储到现有的状态变量中
    state_.Ealpha_hat = estimated_bemf_alpha;      // 存储α轴内部状态
    state_.Ebeta_hat = estimated_bemf_beta;       // 存储β轴内部状态

    float elec_angle = -1.0f*fast_atan2(estimated_bemf_alpha, estimated_bemf_beta);

    return elec_angle;
}

// 在你的luenberger_observer()方法后面添加负载转矩观测器

float FieldOrientedController::load_luenberger_observer(void) {
    
    // ✅ 静态观测器状态变量
    static float x1_hat = 0.0f;                    // 估计的机械角速度 [rad/s]
    static float x2_hat = 0.0f;                    // 估计的负载转矩 [Nm]

    static uint32_t update_count = 0;
    static float innovation_filtered = 0.0f;       // 滤波后的观测误差
    
    // ✅ 观测器设计参数
    float bandwidth_hz = 20.0f;                    // 观测器带宽 [Hz]
    float damping_ratio = 1.0f;                 // 阻尼比 (临界阻尼)
    
    // ✅ 系统参数
    float J = motor_->inertial;             // 转动惯量 [kg⋅m²]
    float B = 0.000f;                               // 阻尼系数 [N⋅m⋅s/rad]
    float dt = current_meas_period;                 // 采样时间 [s]
    
    // ✅ 检查参数有效性

    
    // ✅ 计算观测器增益 (极点配置方法)
    static float L1 = 0.0f;  // 速度观测增益
    static float L2 = 0.0f;  // 负载观测增益
    static bool gains_calculated = false;
    
    if (!gains_calculated) {
        float omega_n = 2.0f * M_PI * bandwidth_hz;  // 自然频率 [rad/s]
        
        // 经典极点配置公式
        L1 = 2.0f * damping_ratio * omega_n ;
        L2 = -J * (omega_n * omega_n );
        
        gains_calculated = true;
    }
    
    update_count++;
    
    // ✅ 获取输入和测量
    float motor_torque =  Iq_measured_filter_ ;     // 电机转矩 [Nm]
    float measured_velocity = *phase_vel_ * 0.1f;  // 机械角速度 [rad/s]
    static float measured_velocity_filtered = 0.0f;
    
    // ✅ 观测器初始化
    if (!observer_initialized) {
        x1_hat = measured_velocity;  // 初始速度设为测量值
        x2_hat = 0.0f;              // 初始负载转矩为0
        innovation_filtered = 0.0f;
        measured_velocity_filtered = 0.0f;
        observer_initialized = true;
        return x2_hat;
    }
    

    
    measured_velocity_filtered += 0.8f * (measured_velocity - measured_velocity_filtered); 



    // ✅ 实现两状态Luenberger观测器
    // 系统模型:
    // dx1/dt = -B/J*x1 + 1/J*motor_torque - 1/J*x2  (机械速度方程)
    // dx2/dt = 0                                      (负载转矩缓变假设)
    //
    // 观测器方程:
    // dx1_hat/dt = -B/J*x1_hat + 1/J*motor_torque - 1/J*x2_hat + L1*(y - x1_hat)
    // dx2_hat/dt = L2*(y - x1_hat)
    
    // ✅ 计算观测误差 (新息)
    float innovation = measured_velocity_filtered - x1_hat;
    
    // ✅ 观测误差滤波 (减少噪声影响)
    innovation_filtered += 0.01f * (innovation - innovation_filtered);
    
    // ✅ 预测步骤 (基于系统动力学)
    float dx1_dt = (-B/J) * x1_hat + (1.0f/J) * motor_torque - (1.0f/J) * x2_hat;
    float dx2_dt = 0.0f;  // 负载转矩假设缓变
    
    x1_hat += dx1_dt * dt;
    x2_hat += dx2_dt * dt;
    
    // ✅ 校正步骤 (基于测量更新)
    x1_hat += L1 * innovation * dt;
    x2_hat += L2 * innovation * dt;
    
    
    // ✅ 返回滤波后的负载转矩估计值
    return x2_hat;
}

// 新增：计算30°±3°范围内的线性补偿因子
float FieldOrientedController::calculate_linear_compensation_factor(float sector_angle_deg) {
    const float COMPENSATION_CENTER_DEG = 0.166666f * M_PI;  // 扇区中心30°
    const float COMPENSATION_RANGE_DEG = 0.0824f;     // ±5°范围

    float angle_diff = sector_angle_deg - COMPENSATION_CENTER_DEG;
    
    float compensation_factor = 0.0f;

    compensation_factor = angle_diff / COMPENSATION_RANGE_DEG;

    if(compensation_factor < -1.0f) {
        compensation_factor = -1.0f;  // 限制在-1到1之间
    } else if (compensation_factor > 1.0f) {
        compensation_factor = 1.0f;
    }
       
    return  compensation_factor;

}

void FieldOrientedController::abc_sign_calculation(float phase , float *a, float *b, float *c)
{
    if(phase > 0 && phase <= 0.333333f*M_PI){
       *a = 1;
       *b = calculate_linear_compensation_factor(phase);
       *c = -1;
    }
    else if(phase > 0.333333f*M_PI && phase <= 0.666666f*M_PI){
       *a = -1.0f*calculate_linear_compensation_factor(phase - 0.333333f*M_PI);
       *b = 1;
       *c = -1;
    }
    else if(phase > 0.6666666f*M_PI && phase <= M_PI){
       *a = -1;
       *b = 1;
       *c = calculate_linear_compensation_factor(phase - 0.6666666f*M_PI);
    }
    else if(phase > M_PI && phase <= 1.333333f*M_PI){
       *a = -1;
       *b = -1.0f*calculate_linear_compensation_factor(phase - M_PI);
       *c = 1;
    }
    else if(phase > 1.333333f*M_PI && phase <= 1.66666f*M_PI){
       *a = calculate_linear_compensation_factor(phase - 1.333333f*M_PI);
       *b = -1;
       *c = 1;
    }
    else if (phase > 1.6666666f*M_PI && phase <= 2*M_PI){
       *a = 1;
       *b = -1;
       *c = -1.0f*calculate_linear_compensation_factor(phase - 1.6666666f*M_PI);
    }
    else{
       *a = 0;
       *b = 0;
       *c = 0;
    }
}

// 简单的相位低通滤波器
float simple_phase_filter(float raw_phase) {
    static float filtered_phase = 0.0f;
    static bool first_run = true;
    
    if (first_run) {
        filtered_phase = raw_phase;
        first_run = false;
        return raw_phase;
    }
    
    // 处理相位跨越
    float phase_diff = raw_phase - filtered_phase;
    if (phase_diff > M_PI) {
        phase_diff -= 2.0f * M_PI;
    } else if (phase_diff < -M_PI) {
        phase_diff += 2.0f * M_PI;
    }
    
    float filter_alpha = 0.85f;  // 低速强滤波，高速弱滤波
    
    filtered_phase += filter_alpha * phase_diff;
    
    // 归一化
    if (filtered_phase > M_PI) {
        filtered_phase -= 2.0f * M_PI;
    } else if (filtered_phase <= -M_PI) {
        filtered_phase += 2.0f * M_PI;
    }
    
    return filtered_phase ;
}
// 在你的foc.cpp中添加简单的线性补偿函数

float FieldOrientedController::simple_linear_load_compensation(float abs_phase_vel) {
    // ✅ 简单的分段线性补偿表
    // 基于你现有的数据点: 30->600, 100->450, 200->350, 400->500
    
    if (abs_phase_vel <= 30.0f) {
        // 0-30 rad/s: 0
        return 0;
    }
    else if (abs_phase_vel <= 100.0f) {
        // 30-100 rad/s: 线性从1000到600
        float ratio = (abs_phase_vel - 30.0f) / (100.0f - 30.0f);
        return 1000.0f + ratio * (600.0f - 1000.0f);
    }
    else if (abs_phase_vel <= 200.0f) {
        // 100-200 rad/s: 线性从600到450
        float ratio = (abs_phase_vel - 100.0f) / (200.0f - 100.0f);
        return 600.0f + ratio * (450.0f - 600.0f);
    }
    else if (abs_phase_vel <= 400.0f) {
        // 200-400 rad/s: 线性从450到500
        float ratio = (abs_phase_vel - 200.0f) / (400.0f - 200.0f);
        return 450.0f + ratio * (500.0f - 450.0f);
    }
    else {
        // 400+ rad/s: 保持500
        return 500.0f;
    }
}

ODriveIntf::MotorIntf::Error FieldOrientedController::get_alpha_beta_output(
        uint32_t output_timestamp, std::optional<float2D>* mod_alpha_beta,
        std::optional<float>* ibus) {

    if (!vbus_voltage_measured_.has_value() || !Ialpha_beta_measured_.has_value()) {
        // FOC didn't receive a current measurement yet.
        return ODriveIntf::MotorIntf::Error::ERROR_CONTROLLER_INITIALIZING;
    } else if (abs((int32_t)(i_timestamp_ - ctrl_timestamp_)) > MAX_CONTROL_LOOP_UPDATE_TO_CURRENT_UPDATE_DELTA) {
        // Data from control loop and current measurement are too far apart.
        return ODriveIntf::MotorIntf::Error::ERROR_BAD_TIMING;
    }

    // TODO: improve efficiency in case PWM updates are requested at a higher
    // rate than current sensor updates. In this case we can reuse mod_d and
    // mod_q from a previous iteration.

    if (!Vdq_setpoint_.has_value()) {
        //return Motor::ERROR_UNKNOWN_VOLTAGE_COMMAND;
    } else if (!phase_.has_value() || !phase_vel_.has_value()) {
        return ODriveIntf::MotorIntf::Error::ERROR_UNKNOWN_PHASE_ESTIMATE;
    } else if (!vbus_voltage_measured_.has_value()) {
        return ODriveIntf::MotorIntf::Error::ERROR_UNKNOWN_VBUS_VOLTAGE;
    }

    auto [Vd, Vq] = *Vdq_setpoint_;
    float phase = *phase_;
    float phase_vel = *phase_vel_;
    float vbus_voltage = *vbus_voltage_measured_;
    float max_bemf_ratio = 0.8f;     // 最大允许反电动势占母线电压的比例


    std::optional<float2D> Idq;

    // Park transform
    if (Ialpha_beta_measured_.has_value()) {
        auto [Ialpha, Ibeta] = *Ialpha_beta_measured_;
        float I_phase = phase;
        float c_I = 0.0f;
        float s_I = 0.0f;
        cordic_sin_cos(I_phase, &s_I, &c_I);
        

        Idq = {
            c_I * Ialpha + s_I * Ibeta,
            c_I * Ibeta - s_I * Ialpha
        };


        Id_measured_ = Idq->first;
        Iq_measured_ =Idq->second ;

        Id_measured_filter_ += I_measured_report_filter_k_ * (Id_measured_ - Id_measured_filter_);      
        Iq_measured_filter_ += I_measured_report_filter_k_ * (Iq_measured_ - Iq_measured_filter_);

        Iq_measured_filter2_ += 0.00001 * (Iq_measured_ - Iq_measured_filter2_);

    } else {
        Id_measured_ = 0.0f;
        Iq_measured_ = 0.0f;
    }
    q_iq_measured_ = (int16_t)(Iq_measured_filter_ * CURRENT_TO_ADC_RATIO);
    q_id_measured_ = (int16_t)(Id_measured_filter_ * CURRENT_TO_ADC_RATIO);

    float current_squared = Id_measured_filter_ * Id_measured_filter_ + Iq_measured_filter_ * Iq_measured_filter_;

    if(0)//current_squared > 1.0f )
    {

        float current_angle_dq = fast_atan2((float)q_iq_measured_, (float)q_id_measured_);  // 转换回弧度
        float current_angle_stator = current_angle_dq + phase ; // 0.25f * M_PI 是为了将 DQ 坐标系转换为 ABC 坐标系

        if(current_angle_stator < 0) {
            current_angle_stator += 2 * M_PI;
        } else if (current_angle_stator >= 2 * M_PI) {
            current_angle_stator -= 2 * M_PI;
        }


        float sign_a, sign_b, sign_c;
        abc_sign_calculation(current_angle_stator, &sign_a, &sign_b, &sign_c);
    

        motor_->Aphase_deadtime_compensation_ = ((int16_t)(TIM_1_8_DEADTIME_CLOCKS))*sign_a;
        motor_->Bphase_deadtime_compensation_ = ((int16_t)(TIM_1_8_DEADTIME_CLOCKS))*sign_b;
        motor_->Cphase_deadtime_compensation_ = ((int16_t)(TIM_1_8_DEADTIME_CLOCKS))*sign_c;
    }
    else{

       motor_->Aphase_deadtime_compensation_ = 0;
       motor_->Bphase_deadtime_compensation_ = 0;
       motor_->Cphase_deadtime_compensation_ = 0;
    }


    auto [p_gain, i_gain] = *pi_gains_;
    auto [Id, Iq] = *Idq;
    auto [Id_setpoint, Iq_setpoint] = *Idq_setpoint_;



    float mod_to_V = 0.6666666f * vbus_voltage;
    float V_to_mod = 1.0f / mod_to_V;


    if (enable_current_control_) {
        // Current control mode

        if (!pi_gains_.has_value()) {
            return ODriveIntf::MotorIntf::Error::ERROR_UNKNOWN_GAINS;
        } else if (!Idq.has_value()) {
            return ODriveIntf::MotorIntf::Error::ERROR_UNKNOWN_CURRENT_MEASUREMENT;
        } else if (!Idq_setpoint_.has_value()) {
            return ODriveIntf::MotorIntf::Error::ERROR_UNKNOWN_CURRENT_COMMAND;
        }
  
        Vd = 0.f;
        Vq = 0.f;



        if (enable_flux_weakening_) { //
            static const float INV_SQRT3 = 0.57735026919f;  // 1/√3
            float vd_approx = final_v_d_;
            float vq_approx = final_v_q_;

                // 2. 计算电压幅值 √(Vd² + Vq²)
            float voltage_amplitude = MCM_Sqrt((vd_approx * vd_approx + vq_approx * vq_approx) * (1<<16))*0.00390625f;
                    // 3. 计算目标电压 (90%的最大线电压)
            float max_line_voltage = vbus_voltage * INV_SQRT3;
            voltage_target_filter_ += 0.05f*( max_line_voltage * 0.95f - voltage_target_filter_);
            voltage_amplitude_filter_ += 0.05f*( voltage_amplitude - voltage_amplitude_filter_);
            // 4. 计算电压误差f
            float voltage_error = voltage_target_filter_ - voltage_amplitude_filter_;
                // 5. PI控制器计算Id补偿
            float id_fw_compensation = kp_fw_ * voltage_error + integral_fw_;
            
            // 6. Id参考值管理（ST风格）
            if (id_fw_compensation >= 0.0f) {
                // 不需要弱磁，记住当前Id作为基础
                id_offset_ = Id_setpoint;  // 记住原始设定值
                fw_active_ = false;
            } else {
                // 需要弱磁，在基础Id上叠加补偿
                Id_setpoint = id_offset_ + id_fw_compensation;
                fw_active_ = true;
            }
            
            // 7. 去磁保护限制
            if (Id_setpoint < demag_current_limit_) {
                Id_setpoint = demag_current_limit_;
            }
            
            // 8. 计算可用Iq（电流圆限制）
            float iq_sq_available = nominal_current_sq_ - Id_setpoint * Id_setpoint;
            float iq_max_available = MCM_Sqrt(std::max(0.0f, iq_sq_available) * (1<<16))*0.00390625f;
            // 9. 限制Iq参考值
            Iq_setpoint = std::clamp(Iq_setpoint, -iq_max_available, iq_max_available);
            
            bool output_saturated = (Id_setpoint <= demag_current_limit_);
            // 10. 更新积分器（带反饱和保护）
            if (!output_saturated ) {
                integral_fw_ += ki_fw_ * voltage_error * current_meas_period;
                // 积分限制，防止积分饱和
                integral_fw_ = std::clamp(integral_fw_, demag_current_limit_, 0.0f);  // 弱磁只输出负电流
            }
            foc_id_setpoint_ = Id_setpoint;
        }


        if(motor_->config_.R_wL_FF_enable == true) //
        {
            float pm_flux_linkage=0;
            dec_vd_ = 0;
            dec_vq_  =0;

            pm_flux_linkage =  0.44f*motor_->config_.torque_constant/ (motor_->config_.pole_pairs);
            dec_vd_  -= Iq_measured_ * phase_vel * motor_->config_.phase_inductance;
            dec_vd_ += motor_->config_.phase_resistance * Id_measured_ ;
        
             dec_vq_ = Id_measured_ * phase_vel * motor_->config_.phase_inductance;
             dec_vq_ += Iq_measured_ * motor_->config_.phase_resistance ;


           // ===== 4. 动态电感补偿 (可选，高性能需要) =====
            if (0) {
                // dI/dt补偿
                static float Id_last = 0.0f, Iq_last = 0.0f;
                float dt = current_meas_period;
                
                float dId_dt = (Id_measured_filter_ - Id_last) / dt;
                float dIq_dt = (Iq_measured_filter_ - Iq_last) / dt;
                
                dec_vd_ += motor_->config_.phase_inductance * dId_dt;  // L * dId/dt
                dec_vq_ += motor_->config_.phase_inductance * dIq_dt;  // L * dIq/dt
                
                Id_last = Id_measured_filter_;
                Iq_last = Iq_measured_filter_;
            }


            dec_bemf_ = phase_vel * pm_flux_linkage;
            dec_vq_ += dec_bemf_;
        
            // 检查反电动势是否过大
            float max_bemf = vbus_voltage * max_bemf_ratio;
            if (std::abs(dec_bemf_) > max_bemf) {
                
                // 触发速度限制警告
                motor_->set_error(ODriveIntf::MotorIntf::Error::ERROR_UNEXPECTED_EMF);
                return ODriveIntf::MotorIntf::Error::ERROR_UNEXPECTED_EMF;
            }


            Vd = dec_vd_;
            Vq = dec_vq_ ;
  
        }

        float observer_load = load_luenberger_observer();
    
        float ilim = motor_->effective_current_lim();
        Id_setpoint = std::clamp(Id_setpoint, -ilim, ilim);
        Iq_setpoint = std::clamp(Iq_setpoint, -ilim, ilim);
        iq_ = Iq_setpoint;
        id_ = Id_setpoint;

        float abs_phase_vel = fabs(phase_vel);
        float dir = phase_vel > 0 ? 1 : -1;



       // Tor_load_ = simple_linear_load_compensation(abs_phase_vel);
       // Tor_load_ *= dir;
       // Tor_load_ *= 0.001f;


    float base_friction_20c = 0.75f;    // 20°C时的基础摩擦电流 (A)
    float base_friction_60c = 0.6f;    // 60°C时的基础摩擦电流 (A)
    float temp_ref_low = 20.0f;        // 低温参考点
    float temp_ref_high = 60.0f;       // 高温参考点
    
    // ✅ 温度限制和外推
    float temp_clamped = motor_->axis_->fet_thermistor_.aux_temperature_;
    
    // ✅ 线性插值计算温度系数
    float temp_factor;
    if (temp_clamped <= temp_ref_low) {
        temp_factor = base_friction_20c;
    } else if (temp_clamped >= temp_ref_high) {
        temp_factor = base_friction_60c;
    } else {
        // 线性插值
        float ratio = (temp_clamped - temp_ref_low) / (temp_ref_high - temp_ref_low);
        temp_factor = base_friction_20c + ratio * (base_friction_60c - base_friction_20c);
    }

       float module_load = dir*temp_factor; // 转换为Nm

       Tor_load_ = 0;

// 替换第621-630行
Tor_load_ = 0;

    // ✅ 平滑S曲线过渡，避免任何不连续性
    const float TRANSITION_START = 50.0f;   // 开始过渡速度
    const float TRANSITION_MID = 80.0f;     // 中点速度  
    const float TRANSITION_END = 110.0f;     // 完成过渡速度

    float friction_factor = 0.0f;

    if (abs_phase_vel <= TRANSITION_START) {
        // 极低速：线性启动
        friction_factor = abs_phase_vel / TRANSITION_START * 0.3f;  // 最多30%
    } else if (abs_phase_vel <= TRANSITION_MID) {
        // 低速到中速：快速增长
        float ratio = (abs_phase_vel - TRANSITION_START) / (TRANSITION_MID - TRANSITION_START);
        friction_factor = 0.3f + ratio * ratio * 0.5f;  // 二次曲线：30% -> 80%
    } else if (abs_phase_vel <= TRANSITION_END) {
        // 中速到高速：缓慢增长
        float ratio = (abs_phase_vel - TRANSITION_MID) / (TRANSITION_END - TRANSITION_MID);
        friction_factor = 0.8f + ratio * 0.2f;  // 线性：80% -> 100%
    } else {
        // 高速：全补偿
        friction_factor = 1.0f;
    }

    Tor_load_ = module_load * friction_factor;


        Iq_setpoint += Tor_load_;



        float Ierr_d = Id_setpoint - Idq->first;
        float Ierr_q = Iq_setpoint - Idq->second;

        // Apply PI control (V{d,q}_setpoint act as feed-forward terms in this mode)
        mod_d = V_to_mod * (Vd + v_current_control_integral_d_ + Ierr_d * p_gain);
        mod_q = V_to_mod * (Vq + v_current_control_integral_q_ + Ierr_q * p_gain);
 
 
        bool d_axis_saturated = false;
        bool q_axis_saturated = false;



            
            if(mod_d  * mod_d > MAX_VD_SQUARE)
            {           
                mod_d = std::clamp(mod_d, -MAX_VD, MAX_VD);  
                d_axis_saturated  = true;
            }
            
            float remain_square = SQUARE_LIMIT - mod_d * mod_d;

            if(remain_square > 0)
            {
                float vq_max = MCM_Sqrt(int32_t(remain_square * (1<<26))) *0.00012207f ;

                if(fabs(mod_q) > vq_max)
                {
                    mod_q =  std::clamp(mod_q, -vq_max, vq_max);
                    q_axis_saturated = true;
                }
            }
            else
            {
                q_axis_saturated = true;
                mod_q = 0.0f;
            }
            
            if(d_axis_saturated == true)
            {
                v_current_control_integral_d_ *= 0.995f;
            }
            else
            {
                v_current_control_integral_d_ += Ierr_d * (i_gain * current_meas_period);
            }

            if(q_axis_saturated == true)
            {
                v_current_control_integral_q_ *= 0.995f;
            }
            else
            {
                v_current_control_integral_q_ += Ierr_q * (i_gain * current_meas_period);
            }

    } else {
        // Voltage control mode
        mod_d = V_to_mod * Vd;
        mod_q = V_to_mod * Vq;
    }


    final_v_q_  = mod_q * mod_to_V;
    final_v_d_  = mod_d * mod_to_V;

    elec_angle_ = luenberger_observer();


    

    // 在get_alpha_beta_output中使用
    float raw_encoder_phase = phase;  // 保存原始编码器相位

  // phase = simple_phase_filter(raw_encoder_phase);

    if (phase < -M_PI) {
        phase += 2 * M_PI;
    } else if (phase > M_PI) {
        phase -= 2 * M_PI;
    }


    phase1_ = raw_encoder_phase;  // 更新 phase1_ 为原始编码器相位



    phase_error_ = phase1_ - elec_angle_;
    if (phase_error_ < -M_PI) {
        phase_error_ += 2 * M_PI;
    } else if (phase_error_ > M_PI) {
        phase_error_ -= 2 * M_PI;
    }

    float abs_phase_vel = fabs(phase_vel);
    if(abs_phase_vel > 1000)
    {
    //  phase  = elec_angle_;
    }

    // Inverse park transform
    float pwm_phase = phase + phase_vel * ((float)(int32_t)(output_timestamp - ctrl_timestamp_) / (float)TIM_1_8_CLOCK_HZ);



    float c_p = 0.0f;
    float s_p = 0.0f;
    cordic_sin_cos(pwm_phase, &s_p, &c_p);


    float mod_alpha = c_p * mod_d - s_p * mod_q;
    float mod_beta = c_p * mod_q + s_p * mod_d;

    // Report final applied voltage in stationary frame (for sensorless estimator)
    final_v_alpha_ = mod_to_V * mod_alpha;
    final_v_beta_ = mod_to_V * mod_beta;

    *mod_alpha_beta = {mod_alpha, mod_beta};

    if (Idq.has_value()) {
        auto [Id, Iq] = *Idq;
        *ibus = mod_d * Id + mod_q * Iq;
        power_ = vbus_voltage * (*ibus).value();
    }
    
    return ODriveIntf::MotorIntf::ERROR_NONE;
}

void FieldOrientedController::update(uint32_t timestamp) {
   uint32_t mask = cpu_enter_critical();
    {
        ctrl_timestamp_ = timestamp;
        enable_current_control_ = enable_current_control_src_;
        Idq_setpoint_ = Idq_setpoint_src_.present();
        Vdq_setpoint_ = Vdq_setpoint_src_.present();
        phase_ =  phase_src_.present();
        phase_vel_ = phase_vel_src_.present();
        phase_q32_ = *phase_src_q32_;

        q_Idq_setpoint_[0] = Idq_setpoint_->first * CURRENT_TO_ADC_RATIO;
        q_Idq_setpoint_[1] = Idq_setpoint_->second * CURRENT_TO_ADC_RATIO;

        q_Vdq_setpoint_[0] = Vdq_setpoint_->first * VOLTAGE_TO_ADC_RATIO;
        q_Vdq_setpoint_[1] = Vdq_setpoint_->second * VOLTAGE_TO_ADC_RATIO;

        q_phase_ = (*phase_)* PHASE_TO_ADC_RATIO;
        q_phase_vel_ = (*phase_vel_) * VEL_TO_ADC_RATIO ;






    }
    cpu_exit_critical(mask);
}

