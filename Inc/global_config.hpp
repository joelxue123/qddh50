#ifndef __GLOBAL_CONFIG_HPP
#define __GLOBAL_CONFIG_HPP



// 定义电机型号 - 在编译前选择一个
#define MOTOR_MODEL_5025    0
#define MOTOR_MODEL_7025    1
#define MOTOR_MODEL_8025    2



#define MOTOR_MODEL_SELECTED  MOTOR_MODEL_5025  // 默认5025
// 根据电机型号配置参数的宏
#if MOTOR_MODEL_SELECTED == MOTOR_MODEL_5025
    // ─────────────── QDD-5025 配置 ───────────────
    
    // 编码器配置
    #define ENCODER_CS1_90DEG_COMP      1           
    #define ENCODER_CS2_90DEG_COMP      0      
    const bool encoder_2_is_first = true;
    
    const float fet_thermistor_poly_coeffs2[] =
    {432.91f,-634.23f, 383.988f, -62.37f};  //100000 Ohm

    const float CALIBRATION_INCREMENT = 1.0f;
    const float CURRENT_CALIBRATION_INCREMENT = 1.0f;
    const float CURRENT_BASE  = 60.0f;
    const  float PHASE_INDUCTANCE  = 0.00045f;
    const float PHASE_RESISTANCE  = 0.5f;
    const float TORQUE_CONSTANT  = 0.06f;
    const float CURRENT_CONTROL_BANDWIDTH = 4000.0f;  // [Hz]

    const  float CALIBRATION_CURRENT = 5.0f; // [A]
    const float LUCKIN_CURRENT = 3.0f; // [A]

    const float TORQUE_LIM = 50.0f;
    const float CURRENT_LIM = 35.0f;

    const float PEAK_CURRENT = 27.0f;
    const float MOTOR_NOMINAL_CURRENT = 10.0f;

    const float MT600_REG_VALUE = 195;


#elif MOTOR_MODEL_SELECTED == MOTOR_MODEL_7025

    // ─────────────── QDD-7025 配置 ───────────────

    // 编码器配置
    #define ENCODER_CS1_90DEG_COMP      0          
    #define ENCODER_CS2_90DEG_COMP      1      

    const bool encoder_2_is_first = false;
    const float fet_thermistor_poly_coeffs2[] =
    {257.61f, -324.08f,  258.34f, -23.12f};  //3300 Ohm
    
    const float CALIBRATION_INCREMENT = 0.5f;
    const float CURRENT_CALIBRATION_INCREMENT = 1.0f;

    const float CURRENT_BASE  = 90.0f;  // 额定力矩
    const  float PHASE_INDUCTANCE  = 0.00019f;
    const float PHASE_RESISTANCE  = 0.13f;
    const float TORQUE_CONSTANT  = 0.11f;
    const float CURRENT_CONTROL_BANDWIDTH = 6000.0f;  // [Hz]
    const float CALIBRATION_CURRENT = 16.0f; // [A]
    const float LUCKIN_CURRENT = 12.0f; // [A]

    const float TORQUE_LIM = 90.0f;
    const float CURRENT_LIM = 50.0f;

    const float PEAK_CURRENT = 45.0f;
    const float MOTOR_NOMINAL_CURRENT = 25.0f;

    const float MT600_REG_VALUE = 195;


#else
    #error "未定义的电机型号! 请在 main_.hpp 中设置 MOTOR_MODEL_SELECTED"
#endif

#endif // __GLOBAL_CONFIG_HPP