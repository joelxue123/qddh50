
#define __MAIN_CPP__

#include "freertos_vars.h"
#include "interface_can.hpp"

#include "main_.hpp"
#include "low_level.h"
#include "flash_storage.hpp"
#include "can.h"



extern FlashStorage_t flash_storage;

BoardConfig_t board_config;



const float fet_thermistor_poly_coeffs[] =
    {257.61f, -324.08f,  258.34f, -23.12f};  //3300 Ohm
const float fet_thermistor_poly_coeffs2[] =
    {432.91f,-634.23f, 383.988f, -62.37f};  //100000 Ohm
const size_t fet_thermistor_num_coeffs = sizeof(fet_thermistor_poly_coeffs)/sizeof(fet_thermistor_poly_coeffs[1]);


float current_meas_period = CURRENT_MEAS_PERIOD;
ODriveCAN::Config_t can_config;




Axis::Config_t axis_configs;

EncoderHardwareConfig_t encoder_hardware_config;
MotorHardwareConfig_t motor_hardware_config ={
    .timer = TIM1,

};
ThermistorHardwareConfig_t thermistor_hardware_config = {
    .coeffs = fet_thermistor_poly_coeffs,
    .aux_coefficients = fet_thermistor_poly_coeffs2,
    .num_coeffs = 4,
};


 Encoder encoder(encoder_hardware_config,flash_storage.encoder_configs);
 Controller controller(flash_storage.controller_configs);

 OnboardThermistorCurrentLimiter fet_thermistor(thermistor_hardware_config,flash_storage.fet_thermistor_configs);
 OffboardThermistorCurrentLimiter motor_thermistor(flash_storage.motor_thermistor_configs);

 Motor motor(motor_hardware_config,flash_storage.motor_configs);

// 初始化 Axis 对象
 Axis axis(0, flash_storage.axis_configs, encoder, controller, 
                    fet_thermistor, motor_thermistor, motor);


ODriveCAN odCAN(can_config, &hfdcan1);


// Edit these to suit your capture needs
Oscilloscope oscilloscope_{
    &axis.encoder_.vel_estimate_rad_pu_q11_, // trigger_src
    100, // trigger_threshold
    &axis.encoder_.vel_estimate_rad_pu_q11_,// data_src TODO: change data type
};
// &axis.encoder_.vel_estimate_rad_pu_q11_,
//&motor.current_control_.q_iq_measured_

extern "C" {
int odrive_main(void);
void vApplicationStackOverflowHook(xTaskHandle *pxTask, signed portCHAR *pcTaskName) {

        safety_critical_disarm_motor_pwm(axis.motor_);

        safety_critical_disarm_brake_resistor();
        system_stats_.error_code |= ERROR_STACK_OVERFLOW;
    for (;;); // TODO: safe action
}
void vApplicationIdleHook(void) {
    if (system_stats_.fully_booted) {
        system_stats_.uptime = xTaskGetTickCount();
        system_stats_.min_heap_space = xPortGetMinimumEverFreeHeapSize();
        system_stats_.min_stack_space_mediumFrequencyHandle = uxTaskGetStackHighWaterMark(mediumFrequencyHandle);
        system_stats_.min_stack_space_safetyHandle = uxTaskGetStackHighWaterMark(safetyHandle) ;
        system_stats_.min_stack_space_uart_thread = uxTaskGetStackHighWaterMark(uart_thread) ;
        system_stats_.min_stack_space_analog_thread = uxTaskGetStackHighWaterMark(analog_thread_) ;
        system_stats_.min_stack_space_can_thread = uxTaskGetStackHighWaterMark(odCAN.thread_id_);

        // Actual usage, in bytes, so we don't have to math
        system_stats_.stack_usage_mediumFrequencyHandle = system_stats_.min_stack_space_mediumFrequencyHandle;
        system_stats_.stack_usage_safetyHandle =  system_stats_.min_stack_space_safetyHandle;
        system_stats_.stack_usage_uart_thread = system_stats_.min_stack_space_uart_thread;
        system_stats_.stack_usage_analog_thread = system_stats_.min_stack_space_analog_thread;
        system_stats_.stack_usage_can = system_stats_.min_stack_space_can_thread;
 

    }
}
}

int odrive_main(void) {
    axis.setup();
    encoder.setup();
    start_adc_pwm();
    motor.setup();
    odCAN.start_can_server();
    system_stats_.fully_booted = true;

    return 0;
}
