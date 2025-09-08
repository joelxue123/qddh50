#include "open_loop_controller.hpp"
#include "utils.hpp"

#include "axis.hpp"
#include "encoder.hpp"


void OpenLoopController::update(uint32_t timestamp) {
    static float last_total_distance_wrapped2_ =0;
    static int16_t last_index = 0;
    static bool calibration_reset = false;



    if(enabled_ == false)
    {
        return;
    }
    
    auto [prev_Id, prev_Iq] = Idq_setpoint_.previous().value_or(float2D{0.0f, 0.0f});
    auto [prev_Vd, prev_Vq] = Vdq_setpoint_.previous().value_or(float2D{0.0f, 0.0f});
    float phase = phase_.previous().value_or(initial_phase_);
    float phase_vel = phase_vel_.previous().value_or(0.0f);

    (void)prev_Iq; // unused
    (void)prev_Vq; // unused

    float dt = (float)(timestamp - timestamp_) / (float)TIM_1_8_CLOCK_HZ;
    
    float max_current_ramp = std::abs(max_current_ramp_);
    float max_voltage_ramp = std::abs(max_voltage_ramp_);
    float max_phase_vel_ramp = std::abs(max_phase_vel_ramp_);

    Idq_setpoint_ = {
        std::clamp(target_current_, prev_Id - max_current_ramp * dt, prev_Id + max_current_ramp * dt),
        0.0f
    };
    Vdq_setpoint_ = {
        std::clamp(target_voltage_, prev_Vd - max_voltage_ramp * dt, prev_Vd + max_voltage_ramp * dt),
        0.0f
    };

    
    phase_vel = std::clamp(target_vel_, phase_vel - max_phase_vel_ramp * dt, phase_vel + max_phase_vel_ramp * dt);
    phase_vel_ = phase_vel;
    phase_ = wrap_pm_pi(phase + phase_vel * dt);
    total_distance_ = total_distance_.previous().value_or(0.0f) + phase_vel * dt;


    float dir = 0;
    if(target_vel_ >0)
    {
        dir =1;
    }
    if(target_vel_ < 0)
    {
        dir = -1;
    }
    else
    {
        dir = 0;
    }

    
    total_distance_wrapped_ = wrap_pm_pi(initial_phase_ / 10.f );

    if(true  == wrapped_enabled_)
    {
        if(dir*( last_total_distance_wrapped_ - total_distance_wrapped_ ) > 3.0f )
        {
            total_distance_ = total_distance_wrapped_ * 10;
        }
    }


    last_total_distance_wrapped_ = total_distance_wrapped_;
    
    
        axis_->open_loop_encoder_pos_ = int16_t(total_distance_wrapped_ *32768/PI)  - init_gear_pos_;
        axis_->encoder_erro_ =  axis_->open_loop_encoder_pos_ -  axis_->encoder_.pos_abs_;
        if(axis_->encoder_erro_ > 30000)
        {
            axis_->encoder_erro_ -= 32768;
        }

        if(axis_->encoder_erro_ < -30000)
        {
            axis_->encoder_erro_ += 32768;
        }
        
        
        if( dir*(last_total_distance_wrapped2_ - axis_->encoder_.pos_abs_  )> 32000 )
        {
           // init_gear_pos_ =   int16_t(total_distance_wrapped_ *32768/PI);
           // calibration_reset = true;
        }

        // 计算标定点索引（编码器位置的高8位）
        uint8_t current_index = (axis_->open_loop_encoder_pos_ & 0xffff) >> 8;

        // 更新标定数据
        if ((current_index != last_index || calibration_reset) && (!axis_->encoder_.config_.applyencoder_error_table)) {
            
            if(current_index < 256)
            {
                if(dir > 0)
                {
                 //   axis_->encoder_.positive_erro[current_index] = (int16_t)axis_->encoder_erro_;
                }
                else if(dir < 0)
                {
                  //  axis_->encoder_.negative_erro[current_index] = (int16_t)axis_->encoder_erro_;
                }

                axis_->final_erro_ =  (axis_->encoder_.positive_erro[current_index] +  axis_->encoder_.negative_erro[current_index]);
                if(axis_->final_erro_ > 16384)
                {
                axis_->final_erro_ -= 32768;
                }

                if(axis_->final_erro_ < -16384)
                {
                axis_->final_erro_ += 32768;
                }

                axis_->encoder_.config_.encoder_error_table_[current_index] = axis_->final_erro_/2;
            }
            
            last_index = current_index;
            calibration_reset = false;
        
        }
        axis_->positive_erro_ = axis_->encoder_.positive_erro[current_index];
        axis_->negative_erro_ = axis_->encoder_.negative_erro[current_index];
        axis_->encoder_.config_.encoder_error_table_[current_index] = axis_->final_erro_/2;
        last_total_distance_wrapped2_ =  axis_->encoder_.pos_abs_;


    timestamp_ = timestamp;
}
