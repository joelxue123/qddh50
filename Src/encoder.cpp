#include "encoder.hpp"

#include "axis.hpp"
#include "motor.hpp"
#include "interfaces.hpp"
#include "controller.hpp"
#include "spi.h"
#include "main_.hpp"


Encoder::Encoder(const EncoderHardwareConfig_t& hw_config,
                Config_t& config) :
        hw_config_(hw_config),
        config_(config)
{

}

void Encoder::set_cs_high(int port)
{
    if(mode_ & MODE_FLAG_ABS)
    {  
        LL_GPIO_SetOutputPin(SPI3_Pin_CS_Port, SPI3_Pin_CS); // 设置 CS 初始为低电平（激活）
    }    


    LL_GPIO_SetOutputPin(spi_cs1_config.port, spi_cs1_config.pin);
    LL_GPIO_SetOutputPin(spi_cs2_config.port, spi_cs2_config.pin);
    
}


void Encoder::set_cs_low(int port)
{

    if(port == 1)
    {
        LL_GPIO_ResetOutputPin(spi_cs1_config.port, spi_cs1_config.pin); // 激活 CS
    }
    else if(port == 2)
    {
        LL_GPIO_ResetOutputPin(spi_cs2_config.port, spi_cs2_config.pin); // 激活 CS
    }
}


/**
 * @brief Safe SPI read/write function with timeout
 * @param spi_hardware: SPI peripheral pointer
 * @param data: 16-bit data to transmit
 * @return received data or 0xFFFF on error
 */
uint16_t SPI_RW(SPI_TypeDef *spi_hardware, uint16_t data) {
    constexpr uint32_t SPI_TIMEOUT = 1000; // 1ms timeout
    uint32_t start_time = HAL_GetTick();

    // Wait for TX buffer empty with timeout
    while (!LL_SPI_IsActiveFlag_TXE(spi_hardware)) {
        if ((HAL_GetTick() - start_time) > SPI_TIMEOUT) {
            return 0xFFFF;  // Timeout error
        }
    }

    // Transmit data
    LL_SPI_TransmitData16(spi_hardware, data);

    // Reset timeout for receive
    start_time = HAL_GetTick();

    // Wait for RX buffer not empty with timeout
    while (!LL_SPI_IsActiveFlag_RXNE(spi_hardware)) {
        if ((HAL_GetTick() - start_time) > SPI_TIMEOUT) {
            return 0xFFFF;  // Timeout error
        }
    }

    // Read received data
    return LL_SPI_ReceiveData16(spi_hardware);
}

#define MA600_CMD_REG_READ		0XD2   //
#define MA600_CMD_REG_WRITE		0Xea54	 //
#define MA600_CMD_STORE_NVM  0Xea55
#define MA600_CMD_NVM_0  0Xea00
#define MA600_CMD_NVM_1  0Xea01



uint8_t readMagAlphaRegister(SPI_TypeDef *spi_hardware, SpiCsConfig &spi_cs_config,uint8_t address)
{

    uint8_t txData[4];

    txData[0]=MA600_CMD_REG_READ;
    txData[1]=address;
    txData[2]=0x00;
    txData[3]=0x00;

    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);
    LL_GPIO_ResetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为低电平（激活）
    vTaskDelay(0);

    int16_t header =   (txData[0] <<8) | txData[1] ;
    SPI_RW(spi_hardware,header);


    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);
    LL_GPIO_ResetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为低电平（激活）
    vTaskDelay(0);

    uint16_t ret =  0 ;
    ret = SPI_RW(spi_hardware,0x0000);
    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);

    return ret;



}


uint8_t writeMagAlphaRegister(SPI_TypeDef *spi_hardware,  SpiCsConfig &spi_cs_config,uint8_t address, uint8_t value)
{
    uint8_t txData[6];

    txData[0]=0xea;
    txData[1]=0x54;
    txData[2]=address;
    txData[3]=value;
    txData[4]=0x00;
    txData[5]=0x00;



    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);
    LL_GPIO_ResetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为低电平（激活）
    vTaskDelay(0);

    int16_t header =   (txData[0] <<8) | txData[1] ;
    SPI_RW(spi_hardware,header);

    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);
    LL_GPIO_ResetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为低电平（激活）
    vTaskDelay(0);

    int16_t data = (txData[2] <<8) | txData[3] ;
    SPI_RW(spi_hardware,data);

    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);
    LL_GPIO_ResetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为低电平（激活）
    vTaskDelay(0);

    SPI_RW(spi_hardware,0x0000);
    
    LL_GPIO_SetOutputPin(spi_cs_config.port, spi_cs_config.pin); // 设置 CS 初始为高电平（非激活）
    vTaskDelay(0);

  return 0;
}


void Encoder::setup() {
   // HAL_TIM_Encoder_Start(hw_config_.timer, TIM_CHANNEL_ALL);
   // set_idx_subscribe();

   config_.is_high_speed_encode_query_enabled = false;
   vTaskDelay(100);
    error_ = ERROR_NONE;
    update_pll_gains();

    if (config_.pre_calibrated) {
            is_ready_ = true;
    }

    mode_ = config_.mode;
    abs_spi_cs_pin_init();
    if(mode_ & MODE_FLAG_ABS){
        
        abs_spi_init();

    }
    else if(mode_ & MODE_FLAG_485_ABS)
    {
        abs_485_cs_pin_init();
        abs_485_init();
    }
    
    cpr_inverse_ = 1.0f / config_.cpr;
    GearboxOutputEncoder_cpr_inverse_ = 1.0f / config_.GearboxOutputEncoder_cpr;


    writeMagAlphaRegister(SPI1,spi_cs1_config,0x02, config_.mt600_reg_value_);  // 180 - 200
    uint8_t ret = readMagAlphaRegister(SPI1,spi_cs1_config,0X02);
    if(ret != config_.mt600_reg_value_)
    {
        set_error(ERROR_NO_RESPONSE);
    }
    writeMagAlphaRegister(SPI1,spi_cs1_config,0x03, 0x02);



    writeMagAlphaRegister(SPI1,spi_cs2_config,0x02, config_.mt600_reg_value_);  // 180 - 200
    ret = readMagAlphaRegister(SPI1,spi_cs2_config,0X02);
    if(ret != config_.mt600_reg_value_)
    {
        set_error(ERROR_NO_RESPONSE);
    }

    writeMagAlphaRegister(SPI1,spi_cs2_config,0x03, 0x02);

//    writeMagAlphaRegister(SPI1,0x0d, 0x0a);

    config_.is_high_speed_encode_query_enabled = true;
    
}


void Encoder::update_mt600_reg(uint8_t reg_value)
{
    config_.is_high_speed_encode_query_enabled = false;
    writeMagAlphaRegister(SPI1,spi_cs1_config,0x02, reg_value);  // 180 - 200
    writeMagAlphaRegister(SPI1,spi_cs1_config,0x03, 0x02);
    writeMagAlphaRegister(SPI1,spi_cs2_config,0x02, reg_value);  // 180 - 200
    writeMagAlphaRegister(SPI1,spi_cs2_config,0x03, 0x02);

    config_.is_high_speed_encode_query_enabled = true;

}

void Encoder::set_error(Error error) {
    vel_estimate_valid_ = false;
    pos_estimate_valid_ = false;
    error_ = static_cast<Error>(static_cast<uint32_t>(error_) | static_cast<uint32_t>(error));
    axis_->error_ = static_cast<Axis::Error>(
        static_cast<uint32_t>(axis_->error_) | 
        static_cast<uint32_t>(Axis::ERROR_ENCODER_FAILED)
    );

}

bool Encoder::do_checks(){
    return error_ == ERROR_NONE;
}

//--------------------
// Hardware Dependent
//--------------------

// Triggered when an encoder passes over the "Index" pin
// TODO: only arm index edge interrupt when we know encoder has powered up
// (maybe by attaching the interrupt on start search, synergistic with following)
void Encoder::enc_index_cb() {
    if (config_.use_index) {
        set_circular_count(0, false);
        if (config_.zero_count_on_find_idx)
            set_linear_count(0); // Avoid position control transient after search
        if (config_.pre_calibrated) {
            is_ready_ = true;

        } else {
            // We can't use the update_offset facility in set_circular_count because
            // we also set the linear count before there is a chance to update. Therefore:
            // Invalidate offset calibration that may have happened before idx search
            is_ready_ = false;
        }
        index_found_ = true;
    }

    // Disable interrupt

}

void Encoder::set_idx_subscribe(bool override_enable) {
}

void Encoder::update_pll_gains() {

    pll_kp_ = 2.0f * config_.bandwidth;  // basic conversion to discrete time
    pll_ki_ = 0.25f * (pll_kp_ * pll_kp_); // Critically damped 0.025f

    gear_pll_kp_ = 2.0f * config_.bandwidth;  // basic conversion to discrete time
    gear_pll_ki_ = 0.25f * (gear_pll_kp_ * gear_pll_kp_); // Critically damped 0.025f
    // Check that we don't get problems with discrete time approximation
    if (!(current_meas_period * pll_kp_ < 1.0f)) {
        set_error(ERROR_UNSTABLE_GAIN);
    }
}

void Encoder::check_pre_calibrated() {
    // TODO: restoring config from python backup is fragile here (ACIM motor type must be set first)
    if (!is_ready_ && axis_->motor_.config_.motor_type != Motor::MOTOR_TYPE_ACIM)
        config_.pre_calibrated = false;
    if (mode_ == MODE_INCREMENTAL && !index_found_)
        config_.pre_calibrated = false;
}

// Function that sets the current encoder count to a desired 32-bit value.
void Encoder::set_linear_count(int32_t count) {
    // Disable interrupts to make a critical section to avoid race condition
    uint32_t prim = cpu_enter_critical();

    // Update states
    shadow_count_ = count;
    pos_estimate_counts_ = (float)count;
    tim_cnt_sample_ = count;

    //Write hardware last


    cpu_exit_critical(prim);
}

// Function that sets the CPR circular tracking encoder count to a desired 32-bit value.
// Note that this will get mod'ed down to [0, cpr)
void Encoder::set_circular_count(int32_t count, bool update_offset) {
    // Disable interrupts to make a critical section to avoid race condition
    uint32_t prim = cpu_enter_critical();

    if (update_offset) {
        config_.offset += count - count_in_cpr_;
        config_.offset = mod(config_.offset, config_.cpr);
    }

    // Update states
    count_in_cpr_ = mod(count, config_.cpr);
    pos_cpr_counts_ = (float)count_in_cpr_;

    cpu_exit_critical(prim);
}



bool Encoder::run_index_search() {
    config_.use_index = true;
    index_found_ = false;

    bool status = axis_->run_lockin_spin(axis_->config_.calibration_lockin,false);
    return status;
}

bool Encoder::run_direction_find() {
    int32_t init_enc_val = shadow_count_;
    axis_->motor_.config_.direction = 1; // Must test spin forwards for direction detect logic

    Axis::LockinConfig_t lockin_config = axis_->config_.calibration_lockin;
    lockin_config.finish_distance = lockin_config.vel * 3.0f; // run for 3 seconds
    lockin_config.finish_on_distance = true;
    lockin_config.finish_on_enc_idx = false;
    lockin_config.finish_on_vel = false;
    bool status = axis_->run_lockin_spin(lockin_config,false);

    if (status) {
        // Check response and direction
        if (shadow_count_ > init_enc_val + 8) {
            // motor same dir as encoder
            axis_->motor_.config_.direction = 1;
        } else if (shadow_count_ < init_enc_val - 8) {
            // motor opposite dir as encoder
            axis_->motor_.config_.direction = -1;
        } else {
            axis_->motor_.config_.direction = 0;
        }
    }

    return status;
}

// @brief Turns the motor in one direction for a bit and then in the other
// direction in order to find the offset between the electrical phase 0
// and the encoder state 0.
// TODO: Do the scan with current, not voltage!
bool Encoder::run_offset_calibration() {

    const float start_lock_duration = 1.0f;
    
    // We use shadow_count_ to do the calibration, but the offset is used by count_in_cpr_
    // Therefore we have to sync them for calibration
    shadow_count_ = count_in_cpr_;

    uint32_t mask = cpu_enter_critical();
    {
        // Reset state variables
        axis_->open_loop_controller_.Idq_setpoint_ = {0.0f, 0.0f};
        axis_->open_loop_controller_.Vdq_setpoint_ = {0.0f, 0.0f};
        axis_->open_loop_controller_.phase_ = 0.0f;
        axis_->open_loop_controller_.phase_vel_ = 0.0f;
        axis_->open_loop_controller_.wrapped_enabled_ = false;
        axis_->open_loop_controller_.enabled_ = true;
        axis_->open_loop_controller_.q16_phase_ = 0;
        axis_->open_loop_controller_.q32_total_distance_ = 0;

        config_.calib_scan_distance = 20.0f * M_PI; // [rad]
        config_.calib_scan_omega = 2.0f * M_PI; // rad/s electrical

        config_.offset = 0;
        offset2 = 0;

        float max_current_ramp = axis_->motor_.config_.calibration_current / start_lock_duration * 2.0f;
        axis_->open_loop_controller_.max_current_ramp_ = max_current_ramp;
        axis_->open_loop_controller_.max_voltage_ramp_ = max_current_ramp;
        axis_->open_loop_controller_.max_phase_vel_ramp_ = INFINITY;
        axis_->open_loop_controller_.target_current_ = axis_->motor_.config_.motor_type != Motor::MOTOR_TYPE_GIMBAL ? axis_->motor_.config_.calibration_current : 0.0f;
        axis_->open_loop_controller_.target_voltage_ = axis_->motor_.config_.motor_type != Motor::MOTOR_TYPE_GIMBAL ? 0.0f : axis_->motor_.config_.calibration_current;
        axis_->open_loop_controller_.target_vel_ = 0.0f;
        axis_->open_loop_controller_.total_distance_ = 0.0f;
        axis_->open_loop_controller_.phase_ = axis_->open_loop_controller_.initial_phase_ = wrap_pm_pi(0 - config_.calib_scan_distance / 2.0f);

        axis_->motor_.current_control_.enable_current_control_src_ = (axis_->motor_.config_.motor_type != Motor::MOTOR_TYPE_GIMBAL);
        axis_->motor_.current_control_.Idq_setpoint_src_.connect_to(&axis_->open_loop_controller_.Idq_setpoint_);
        axis_->motor_.current_control_.Vdq_setpoint_src_.connect_to(&axis_->open_loop_controller_.Vdq_setpoint_);
        
        axis_->motor_.current_control_.phase_src_.connect_to(&axis_->open_loop_controller_.phase_);

        axis_->motor_.phase_vel_src_.connect_to(&axis_->open_loop_controller_.phase_vel_);
        axis_->motor_.current_control_.phase_vel_src_.connect_to(&axis_->open_loop_controller_.phase_vel_);
    }
    cpu_exit_critical(mask);

    axis_->wait_for_control_iteration();

    axis_->motor_.arm(&axis_->motor_.current_control_);

    // go to start position of forward scan for start_lock_duration to get ready to scan
    for (size_t i = 0; i < (size_t)(start_lock_duration * 500.0f); ++i) {
        if (!axis_->motor_.is_armed_) {
            return false; // TODO: return "disarmed" error code
        }
        if (axis_->requested_state_ != Axis::AXIS_STATE_UNDEFINED) {
            axis_->motor_.disarm();
            return false; // TODO: return "aborted" error code
        }
        osDelay(1);
    }



    int32_t init_enc_val = shadow_count_;
    uint32_t num_steps = 0;
    int64_t encvaluesum = 0;

    mask = cpu_enter_critical();
    {
        axis_->open_loop_controller_.target_vel_ = config_.calib_scan_omega;
        axis_->open_loop_controller_.total_distance_ = 0.0f;
    }
    cpu_exit_critical(mask);

    // scan forward
    while ((axis_->requested_state_ == Axis::AXIS_STATE_UNDEFINED) && axis_->motor_.is_armed_) {
        bool reached_target_dist = axis_->open_loop_controller_.total_distance_.any().value_or(-INFINITY) >= config_.calib_scan_distance;
        if (reached_target_dist) {
            break;
        }
        encvaluesum += shadow_count_;
        num_steps++;
        osDelay(1);
    }

    // Check response and direction
    if (shadow_count_ > init_enc_val + 8) {
        // motor same dir as encoder
        config_.direction = 1;
        axis_->motor_.config_.direction = 1;
    } else if (shadow_count_ < init_enc_val - 8) {
        // motor opposite dir as encoder
        config_.direction = -1;
        axis_->motor_.config_.direction = -1;
    } else {
        // Encoder response error
        set_error(ERROR_NO_RESPONSE);
        axis_->motor_.disarm();
        return false;
    }

    // Check CPR
    float elec_rad_per_enc = axis_->motor_.config_.pole_pairs * 2 * M_PI * (1.0f / (float)(config_.cpr));
    float expected_encoder_delta = config_.calib_scan_distance / elec_rad_per_enc;
    calib_scan_response_ = std::abs(shadow_count_ - init_enc_val);
    if (std::abs(calib_scan_response_ - expected_encoder_delta) / expected_encoder_delta > config_.calib_range) {
        set_error(ERROR_CPR_POLEPAIRS_MISMATCH);
        axis_->motor_.disarm();
        return false;
    }


        // go to start position of forward scan for start_lock_duration to get ready to scan
    for (size_t i = 0; i < (size_t)(start_lock_duration * 2000.0f); ++i) {
        if (!axis_->motor_.is_armed_) {
            return false; // TODO: return "disarmed" error code
        }
        if (axis_->requested_state_ != Axis::AXIS_STATE_UNDEFINED) {
            axis_->motor_.disarm();
            return false; // TODO: return "aborted" error code
        }

        axis_->open_loop_controller_.phase_ = 0.0f;
        axis_->open_loop_controller_.phase_ = axis_->open_loop_controller_.initial_phase_ = 0;
        axis_->open_loop_controller_.total_distance_ = 0.0f;
        axis_->open_loop_controller_.target_vel_  =0 ;

        osDelay(1);
    }
     is_ready_ = true;
     config_.pre_calibrated = true;
     config_.offset  = pos_abs_;
     offset2  = ma600_2_pos;
     return true;



    mask = cpu_enter_critical();
    {
        axis_->open_loop_controller_.target_vel_ = -config_.calib_scan_omega;
    }
    cpu_exit_critical(mask);

    // scan backwards
    while ((axis_->requested_state_ == Axis::AXIS_STATE_UNDEFINED) && axis_->motor_.is_armed_) {
        bool reached_target_dist = axis_->open_loop_controller_.total_distance_.any().value_or(INFINITY) <= 0.0f;
        if (reached_target_dist) {
            break;
        }
        encvaluesum += shadow_count_;
        num_steps++;
        osDelay(1);
    }

    // Motor disarmed because of an error
    if (!axis_->motor_.is_armed_) {
        return false;
    }

    axis_->motor_.disarm();

    config_.offset = encvaluesum / num_steps;

    int32_t residual = encvaluesum - ((int64_t)config_.offset * (int64_t)num_steps);
    config_.offset_float = (float)residual / (float)num_steps + 0.5f;  // add 0.5 to center-align state to phase

    if(config_.offset > config_.cpr)
    {
        config_.offset -= config_.cpr;
    }
    is_ready_ = true;
    config_.pre_calibrated = true;
    return true;

}

static bool decode_hall(uint8_t hall_state, int32_t* hall_cnt) {
    switch (hall_state) {
        case 0b001: *hall_cnt = 0; return true;
        case 0b011: *hall_cnt = 1; return true;
        case 0b010: *hall_cnt = 2; return true;
        case 0b110: *hall_cnt = 3; return true;
        case 0b100: *hall_cnt = 4; return true;
        case 0b101: *hall_cnt = 5; return true;
        default: return false;
    }
}

void Encoder::sample_now() {
    switch (mode_) {
        case MODE_HALL: {
            // do nothing: samples already captured in general GPIO capture
        } break;

        case MODE_SINCOS: {
        } break;

        case MODE_SPI_ABS_AMS:
        case MODE_SPI_ABS_CUI:
        case MODE_SPI_ABS_AEAT:
        case MODE_SPI_ABS_RLS:
        {
            axis_->motor_.log_timing(ODriveIntf::TIMING_LOG_SAMPLE_NOW);
            // Do nothing
        } break;

        default: {
           //set_error(ERROR_UNSUPPORTED_ENCODER_MODE);
        } break;
    }
}

bool Encoder::abs_spi_init(){



    return true;
}



void Encoder::set_spi_enable(void)
{
    SPI_HandleTypeDef * spi;
    if (config_.is_high_speed_encode_query_enabled == true) 
    {
        abs_spi_cs_pin_init();
        abs_spi_init();

    } 
    else 
    {
        
        spi= hw_config_.motor_spi;
        HAL_SPI_DeInit(spi);
        spi = hw_config_.GearboxOutputEncoder_spi;
        HAL_SPI_DeInit(spi);

        motor_spi_cs_port_ = SPI1_Pin_CS_Port;
        motor_spi_cs_pin_ = SPI1_Pin_CS;

        spi_cs1_config.port = SPI1_Pin_CS_Port;
        spi_cs1_config.pin = SPI1_Pin_CS;

        spi_cs2_config.port = SPI1_Pin_CS_2_Port;
        spi_cs2_config.pin = SPI1_Pin_CS_2;

        GearboxOutputEncoder_spi_cs_port_ = SPI3_Pin_CS_Port;
        GearboxOutputEncoder_spi_cs_pin_ = SPI3_Pin_CS;
        // Init cs pin
        HAL_GPIO_DeInit(motor_spi_cs_port_, motor_spi_cs_pin_);
        HAL_GPIO_DeInit(GearboxOutputEncoder_spi_cs_port_, GearboxOutputEncoder_spi_cs_pin_);

    }


}

bool Encoder::abs_485_init()
{
    return true;
}
  
void Encoder::abs_485_cs_pin_init(){
    // Decode cs pin

    GPIO_TypeDef  *GPIOx = GPIOA;
    uint32_t GPIO_Pin =  GPIO_PIN_2;

    // Init cs pin
    HAL_GPIO_DeInit(GPIOx, GPIO_Pin);
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.Pin = GPIO_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);

    // Write pin high
    HAL_GPIO_WritePin(GPIOx, GPIO_Pin, GPIO_PIN_RESET);
}

bool Encoder::sample(int32_t port)
{
    
    if(update_flag_ != true)
    {
        return false;
    }
    set_cs_high(1);
    update_flag_ = false;

    uint32_t rawVal = SPI1->DR;

            
    if(port == 1)
    {
        ma600_1_pos =  ((rawVal & 0x000000ff)) | ( (rawVal & 0x0000ff00));
        #if ENCODER_CS1_90DEG_COMP
            ma600_1_pos = (ma600_1_pos +65536 - 16384);
            
        #endif
        ma600_1_pos &= 0xffff;
    }
    else if(port == 2)
    {
        ma600_2_pos =  ((rawVal & 0x000000ff)) | ( (rawVal & 0x0000ff00)) ;
        #if ENCODER_CS2_90DEG_COMP
            ma600_2_pos = (ma600_2_pos +65536 - 16384);
        #endif
        ma600_2_pos &= 0xffff;

    }
    else
    {return false;}




    return true;
}
bool Encoder::abs_start_transaction(int32_t port){

    if(config_.is_high_speed_encode_query_enabled == false)
    return true;

    update_flag_ = true;
    set_cs_low(port);


    if (mode_ & MODE_FLAG_485_ABS){
        abs_485_start_transaction();
    }
    else if(mode_ & MODE_FLAG_ABS)
    {
        abs_spi1_start_transaction();
        //abs_spi_pos_updated_ = false;
    }
    else
    {
         return true;
    }
    return true; 
}



bool Encoder::abs_485_start_transaction(){

    return true;
}


bool Encoder::abs_spi1_start_transaction(){

    if (mode_ & MODE_FLAG_ABS){

        SPI1->DR =0;

        abs_spi_pos_updated_ = true;
    }
    return true;
}

bool Encoder::abs_spi3_start_transaction(){

    LL_GPIO_ResetOutputPin(SPI3_Pin_CS_Port, SPI3_Pin_CS); // 设置 CS 初始为低电平（激活）
    if (mode_ & MODE_FLAG_ABS){

        SPI3_TransferDMA((uint8_t*)GearboxOutputEncoder_spi_dma_tx_,(uint8_t*)GearboxOutputEncoder_spi_dma_rx_,6);

        abs_spi_pos_updated_ = true;
    }
    return true;
}

uint8_t ams_parity(uint16_t v) {
    v ^= v >> 8;
    v ^= v >> 4;
    v ^= v >> 2;
    v ^= v >> 1;
    return v & 1;
}

uint8_t cui_parity(uint16_t v) {
    v ^= v >> 8;
    v ^= v >> 4;
    v ^= v >> 2;
    return ~v & 3;
}

void Encoder::abs_spi_cb(){
    HAL_GPIO_WritePin(motor_spi_cs_port_, motor_spi_cs_pin_, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GearboxOutputEncoder_spi_cs_port_, GearboxOutputEncoder_spi_cs_pin_, GPIO_PIN_SET);
    axis_->motor_.log_timing(ODriveIntf::TIMING_LOG_SPI_END);

    uint32_t pos;

    switch (mode_) {
        case MODE_SPI_ABS_AMS: {
            uint16_t rawVal = abs_spi_dma_rx_[0];
            // check if parity is correct (even) and error flag clear
            if (ams_parity(rawVal) || ((rawVal >> 14) & 1)) {
                return;
            }
            pos = rawVal & 0x3fff;
        } break;

        case MODE_SPI_ABS_CUI: {
            uint16_t rawVal = abs_spi_dma_rx_[0];
            // check if parity is correct
            if (cui_parity(rawVal)) {
                return;
            }
            pos = rawVal & 0x3fff;
        } break;

        case MODE_SPI_ABS_RLS: {
          //  uint16_t rawVal = abs_spi_dma_rx_[0];
          //  pos = (rawVal >> 2) & 0x3fff;
          uint32_t rawVal = *(uint32_t *)&abs_spi_dma_rx_[0];
          pos = ((rawVal & 0x0000ff00)) | ( (rawVal & 0x00ff0000)>>16 ) ;
          rawVal = *(uint32_t *)&GearboxOutputEncoder_spi_dma_rx_[0];
          sencond_pos_abs_ =  ((rawVal & 0x0000ff00)<<8) | ( (rawVal & 0x00ff0000)>>8 )| ( (rawVal & 0xff000000)>>24 )  ;
        } break;

        default: {
           set_error(ERROR_UNSUPPORTED_ENCODER_MODE);
           return;
        } break;
    }

    pos_abs_ = pos;
    abs_spi_pos_updated_ = true;
    if (config_.pre_calibrated) {
        is_ready_ = true;
    }
}

void Encoder::abs_spi_cs_pin_init(){
    // Decode cs pin
    motor_spi_cs_port_ = SPI1_Pin_CS_Port;
    motor_spi_cs_pin_ = SPI1_Pin_CS;

    spi_cs1_config.port = SPI1_Pin_CS_Port;
    spi_cs1_config.pin = SPI1_Pin_CS;

    spi_cs2_config.port = SPI1_Pin_CS_2_Port;
    spi_cs2_config.pin = SPI1_Pin_CS_2;

    GearboxOutputEncoder_spi_cs_port_ = SPI3_Pin_CS_Port;
    GearboxOutputEncoder_spi_cs_pin_ = SPI3_Pin_CS;
    // Init cs pin
    HAL_GPIO_DeInit(motor_spi_cs_port_, motor_spi_cs_pin_);
    HAL_GPIO_DeInit(spi_cs2_config.port, spi_cs2_config.pin);
    HAL_GPIO_DeInit(GearboxOutputEncoder_spi_cs_port_, GearboxOutputEncoder_spi_cs_pin_);
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.Pin = motor_spi_cs_pin_;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(motor_spi_cs_port_, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = spi_cs2_config.pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(spi_cs2_config.port, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GearboxOutputEncoder_spi_cs_pin_;
    HAL_GPIO_Init(GearboxOutputEncoder_spi_cs_port_, &GPIO_InitStruct);

    // Write pin high
    HAL_GPIO_WritePin(motor_spi_cs_port_, motor_spi_cs_pin_, GPIO_PIN_SET);
    HAL_GPIO_WritePin(spi_cs2_config.port, spi_cs2_config.pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GearboxOutputEncoder_spi_cs_port_, GearboxOutputEncoder_spi_cs_pin_, GPIO_PIN_SET);
}

static constexpr float TWO_PI = 2.0f * M_PI;   

bool Encoder::update() {
    // update internal encoder state.
    int32_t delta_enc = 0,gear_delta_enc = 0;
    int32_t pos_abs_latched = pos_abs_; //LATCH
    switch (mode_) {
        case MODE_INCREMENTAL: {
            //TODO: use count_in_cpr_ instead as shadow_count_ can overflow
            //or use 64 bit
            int16_t delta_enc_16 = (int16_t)tim_cnt_sample_ - (int16_t)shadow_count_;
            delta_enc = (int32_t)delta_enc_16; //sign extend
        } break;

        case MODE_HALL: {
            int32_t hall_cnt;
            if (decode_hall(hall_state_, &hall_cnt)) {
                delta_enc = hall_cnt - count_in_cpr_;
                delta_enc = mod(delta_enc, 6);
                if (delta_enc > 3)
                    delta_enc -= 6;
            } else {
                if (!config_.ignore_illegal_hall_state) {
                    set_error(ERROR_ILLEGAL_HALL_STATE);
                    return false;
                }
            }
        } break;

        case MODE_SINCOS: {
            float phase = fast_atan2(sincos_sample_s_, sincos_sample_c_);
            int fake_count = (int)(1000.0f * phase);
            //CPR = 6283 = 2pi * 1k

            delta_enc = fake_count - count_in_cpr_;
            delta_enc = mod(delta_enc, 6283);
            if (delta_enc > 6283/2)
                delta_enc -= 6283;
        } break;
        
        case MODE_SPI_ABS_RLS:
        case MODE_SPI_ABS_AMS:
        case MODE_SPI_ABS_CUI: 
        case MODE_SPI_ABS_AEAT: {

            if(config_.is_high_speed_encode_query_enabled == false)
            return true;
            
            sample(ma600_cs);
            


            int32_t diff = ma600_2_pos - ma600_1_pos;
            if (diff > 32768) diff -= 65536;
            if (diff < -32768) diff += 65536;
            static bool first_run = true;
            static int32_t last_diff = 0;
            static int32_t diff_filter = 0;

            if (first_run) { 
                first_run = false;
                diff_filter = diff;

            }

            int32_t diff_filter_coeff_   = 32768; //滤波系数
            diff_filter =  (diff_filter_coeff_*diff +  (32768 - diff_filter_coeff_)*diff_filter)/32768; //滤波
            if(abs(diff - last_diff) > 400) //突变检测
            {
                diff_filter = last_diff; //突变时保持不变
            }
            else
            {
                last_diff = diff;
            }
            
            // ✅ 改进的可信区间检测（边界条件正确）
            

            // 区间1: 0度位置附近 [-8192, 8192]
            if (ma600_2_pos >= -8192 && ma600_2_pos <= 8192) {
                ma600_2_trust = true;
            }
            // 区间2: 180度位置附近（负侧）[-32768, -24576]
            else if (ma600_2_pos >= -32768 && ma600_2_pos <= -24576) {
                ma600_2_trust = true;
            }
            // 区间3: 180度位置附近（正侧）[24576, 32767]
            else if (ma600_2_pos >= 24576 && ma600_2_pos <= 32767) {
                ma600_2_trust = true;
            }
            else {
                ma600_2_trust = false;
            }

            if((false == encoder_2_is_first))
            {
                ma600_2_trust = !ma600_2_trust;
            }

          //  ma600_2_trust = true;  //仅仅在5025使用
            if(ma600_2_trust)
            {
                pos_abs_raw_ = ma600_2_pos - diff_filter/2;
            }
            else
            {
                pos_abs_raw_ = ma600_1_pos + diff_filter/2;
            }
            

            pos_abs_raw_ -= config_.offset;
            pos_abs_raw_ = pos_abs_raw_ & 0xffff;


            if( true == config_.applyencoder_error_table)
            {
                uint8_t index_low = (pos_abs_raw_ >> 8) & 0xff;
                uint8_t index_high = (index_low + 1) & 0xff;  // 处理255->0的跨越
                uint8_t fraction = pos_abs_raw_ & 0xff;
                
                // 线性插值获得精确的误差值
                int16_t error_low = config_.encoder_error_table_[index_low]  ;
                int16_t error_high = config_.encoder_error_table_[index_high] ;
                int16_t error = error_low + ((error_high - error_low) * fraction) /256;
    
                pos_abs_raw_ += error;
                pos_abs_raw_ = pos_abs_raw_ & 0xffff;

            }
            
            //pos_abs_ = config_.cpr - pos_abs_; //取反
            int32_t filter_coeff_   = 32768;
            pos_abs_ =  (filter_coeff_*pos_abs_raw_ +  (32768 - filter_coeff_)*pos_abs_)/32768; //滤波

            bool encoder_error_detected = false;
            
            if (abs_spi_pos_updated_ == false) {
                    //todo                    
            } else {
               // bool dma_flag = __HAL_DMA_GET_FLAG(hw_config_.motor_spi->hdmatx, DMA_FLAG_TCIF1_5);
                if(0)  //todo
                {
                    encoder_error_detected = true;
                   raw_data1_++;
                }
                abs_spi_dma_rx_[0] = 0;
            }
            
            if(encoder_error_detected)
            {
                axis_->axis_state_.erro = Axis::ENCOS_ERRO::ENCOS_ERROR_ABS_SPI_COM_FAIL;
                set_error(ERROR_ABS_SPI_COM_FAIL);
            }

            pos_abs_latched = pos_abs_;
            abs_spi_pos_updated_ = false;
            delta_enc = pos_abs_latched - count_in_cpr_; //LATCH
            delta_enc = mod(delta_enc, config_.cpr);
            if (delta_enc > config_.cpr/2) {
                delta_enc -= config_.cpr;
            }

            int32_t rawVal = *(uint32_t *)&GearboxOutputEncoder_spi_dma_rx_[0];
            sencond_pos_abs_ =  (GearboxOutputEncoder_spi_dma_rx_[2]<<16) | (GearboxOutputEncoder_spi_dma_rx_[3]<<8) | (GearboxOutputEncoder_spi_dma_rx_[4]&0xf8) ; 
            sencond_pos_abs_ >>= 8;
            sencond_pos_abs_ = config_.GearboxOutputEncoder_cpr - sencond_pos_abs_; //取反

            //sencond_pos_abs_ = apply_calibration(sencond_pos_abs_);
            
            gear_single_turn_abs_ = sencond_pos_abs_;

            gear_single_turn_abs_by_user_ = gear_single_turn_abs_ - config_.Gearoffset;

            // while(gear_single_turn_abs_by_user_ > HALF_CPR) {
            //     gear_single_turn_abs_by_user_ -= 2 * HALF_CPR;
            // }
            // while(gear_single_turn_abs_by_user_ < -HALF_CPR) {
            //     gear_single_turn_abs_by_user_ += 2 * HALF_CPR;
            // }

                      
            sector_ = (gear_single_turn_abs_by_user_ * 256) / CPR_PER_GEAR_SECTOR;

            // 计算电机在当前分区内的位置
            int16_t motor_pos_corrected = pos_abs_  - axis_->config_.motor_offset;

            // 方法1: 基于电机绝对位置计算分区内位置
            motor_pos_in_sector_ = motor_pos_corrected /25;
            hybrid_position_ = (sector_ *  CPR_PER_GEAR_SECTOR >>8)  + motor_pos_in_sector_;

                        // 每个 sector 的宽度
            int32_t sector_size = CPR_PER_GEAR_SECTOR >>8;
            int32_t sector_size_half = sector_size >>1;
            
            while(1)
            {
                int16_t pos_error = hybrid_position_ - gear_single_turn_abs_by_user_;

                if( pos_error > HALF_CPR)
                {
                    pos_error -= 2*HALF_CPR;
                }
                else if( pos_error < -HALF_CPR)
                {
                    pos_error += 2*HALF_CPR;
                }


                if (pos_error > sector_size_half) {
                    sector_ -= 1;
                } else if (pos_error < -sector_size_half) {
                    sector_ += 1;
                    
                } else {
                    break;
                }

                hybrid_position_ = sector_ * sector_size + motor_pos_in_sector_;
            }
            
            int16_t gear_single_turn_abs_after_calibration = hybrid_position_;
            
            if(first_init_cnt_ > 0)
            {
                first_init_cnt_ --;
                GearboxOutputEncoder_count_in_cpr_ = gear_single_turn_abs_after_calibration;
                GearboxOutputEncoder_turns_ = 0;
                            // 添加速度估计初始化
   
            
            // 初始化PLL状态
                count_in_cpr_ = pos_abs_latched;
                pos_estimate_counts_ = (float)shadow_count_;
                pos_cpr_counts_ = (float)count_in_cpr_;
                delta_enc = 0;

            }

            gear_delta_enc =  gear_single_turn_abs_after_calibration - GearboxOutputEncoder_count_in_cpr_; //LATCH
            GearboxOutputEncoder_count_in_cpr_ = gear_single_turn_abs_after_calibration;
            if (gear_delta_enc > HALF_CPR) {
                GearboxOutputEncoder_turns_ -=  1;
            }
            else if (gear_delta_enc < -HALF_CPR) {
                GearboxOutputEncoder_turns_ +=  1;
            }
            else
            {}

                          
            if( (GearboxOutputEncoder_turns_ > 2) || (GearboxOutputEncoder_turns_ < -2) )
            {
                GearboxOutputEncoder_turns_ = 0;
            }
            

            GearboxOutputEncoder_counts = GearboxOutputEncoder_turns_*2*HALF_CPR+ gear_single_turn_abs_after_calibration;
            gearboxpos_ = GearboxOutputEncoder_counts * GearboxOutputEncoder_cpr_inverse_;

        

            gear_boxpos_rad_ = gearboxpos_ *TWO_PI;
            gearboxpos_rad_pu_q15_ = (int32_t)(gear_boxpos_rad_ * axis_->position_coeff_motor2encos);
            

        }break;
        default: {
            delta_enc = pos_abs_latched - count_in_cpr_; //LATCH
            delta_enc = mod(delta_enc, config_.cpr);
            if (delta_enc > config_.cpr/2) {
                delta_enc -= config_.cpr;
            }
           //set_error(ERROR_UNSUPPORTED_ENCODER_MODE);
           //return false;
        } break;
    }

    shadow_count_ += delta_enc;
    count_in_cpr_ += delta_enc;
    count_in_cpr_ = mod(count_in_cpr_, config_.cpr);

    if( (mode_ & MODE_FLAG_ABS) | (mode_ & MODE_FLAG_485_ABS) )
    {
        count_in_cpr_ = pos_abs_latched;
        

    }
        

    //// run pll (for now pll is in units of encoder counts)
    // Predict current pos
    pos_estimate_counts_ += current_meas_period * vel_estimate_counts_;
    pos_cpr_counts_      += current_meas_period * vel_estimate_counts_;
  //  gear_pos_cpr_counts_      += current_meas_period * gear_vel_estimate_counts_;

    // discrete phase detector
    float delta_pos_counts = (float)(shadow_count_ - (int32_t)std::floor(pos_estimate_counts_));
    float delta_pos_cpr_counts = (float)(count_in_cpr_ - (int32_t)std::floor(pos_cpr_counts_));
        // ✅ 最简化版本
    float half_cpr = (float)(config_.cpr>>1);
    if (delta_pos_cpr_counts > half_cpr) {
        delta_pos_cpr_counts -= (float)(config_.cpr);
    } else if (delta_pos_cpr_counts < -half_cpr) {
        delta_pos_cpr_counts += (float)(config_.cpr);
    }

  //  float delta_pos_gear_counts = (float)(sencond_pos_abs_ - (int32_t)std::floor(gear_pos_cpr_counts_));
  //  delta_pos_gear_counts = wrap_pm(delta_pos_gear_counts, 0.5f * (float)(config_.GearboxOutputEncoder_cpr));

    // pll feedback
    pos_estimate_counts_ += current_meas_period * pll_kp_ * delta_pos_counts;
    pos_cpr_counts_ += current_meas_period * pll_kp_ * delta_pos_cpr_counts;
    float cpr = config_.cpr;
    while (pos_cpr_counts_ >= cpr) {
        pos_cpr_counts_ -= cpr;
    }
    while (pos_cpr_counts_ < 0.0f) {
        pos_cpr_counts_ += cpr;
    }

  //  gear_pos_cpr_counts_ += current_meas_period * gear_pll_kp_ * delta_pos_gear_counts;
   // gear_pos_cpr_counts_ = fmodf_pos(gear_pos_cpr_counts_, (float)(config_.GearboxOutputEncoder_cpr));

    vel_estimate_counts_ += current_meas_period * pll_ki_ * delta_pos_cpr_counts;
  //  gear_vel_estimate_counts_ += current_meas_period * gear_pll_ki_ * delta_pos_gear_counts;

    vel_estimate_ = vel_estimate_counts_ * cpr_inverse_;
    gear_vel_estimate_rad_ = (*vel_estimate_.present()) * TWO_PI*axis_->gear_ratio_inverse_;
    gear_vel_estimate_rad_pu_q11_ = gear_vel_estimate_rad_ * axis_->speed_coeff_motor2encos;

  //  gear_vel_estimate_ = gear_vel_estimate_counts_ * GearboxOutputEncoder_cpr_inverse_;

    float pos_cpr_last = pos_cpr_;
    (void)pos_cpr_last;

    pos_estimate_ = pos_estimate_counts_  * cpr_inverse_;
    pos_estimate_rad_  = (*pos_estimate_.present()) *TWO_PI;
    pos_estimate_rad_pu_q15_ = (int32_t)(pos_estimate_rad_ * axis_->position_coeff_motor2encos);

    //// run encoder count interpolation
    int16_t corrected_enc = count_in_cpr_ ;
    int16_t elec_enc = corrected_enc * axis_->motor_.config_.pole_pairs;
    
    phase_q32_ = (int32_t)elec_enc <<16;

    float interpolated_enc = elec_enc;

    //// compute electrical phase
    //TODO avoid recomputing elec_rad_per_enc every time
    float elec_rad_per_enc = TWO_PI * cpr_inverse_;
    float ph = elec_rad_per_enc * (interpolated_enc);
    // ph = fmodf(ph, 2*M_PI);

    vel_estimate_valid_ = true;
    pos_estimate_valid_ = true;
 
   if (is_ready_) {
        phase_ = ph;
        phase_vel_ = (TWO_PI) * (*vel_estimate_.present())* axis_->motor_.config_.pole_pairs ;
    }

    return true;
}
