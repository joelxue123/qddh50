#include "open_loop_controller.hpp"
#include "utils.hpp"

#include "axis.hpp"
#include "encoder.hpp"

void OpenLoopController::filter_error(int16_t* error, int16_t *filter_error,int n_ticks, int window){
	float window_buffer[window];
	memset(window_buffer, 0, window*sizeof(float));
	float window_sum = 0;
	int buffer_index = 0;
	// fill the inital window buffer
	for (int i = 0; i < window; i++) {
		int ind = n_ticks - window/2 -1 + i;
		window_buffer[i] = error[ind % n_ticks];
		window_sum += window_buffer[i];
	}
	// calculate the moving average

	for (int i = 0; i < n_ticks; i++)
	{
		// Update buffer
		window_sum -= window_buffer[buffer_index];
		window_buffer[buffer_index] = error[( i + window/2 ) %n_ticks];
		window_sum += window_buffer[buffer_index];
		// update the buffer index
		buffer_index = (buffer_index + 1) % window;

		// Update filtered error
		filter_error[i] = window_sum / (float)window;
		// update the mean value

	}

}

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
    axis_->dir = dir *1000;
    
    total_distance_wrapped_ = wrap_pm_pi(total_distance_.present().value_or(0.0f) / 10.f );

    if(true  == wrapped_enabled_)
    {
        if(dir*( last_total_distance_wrapped_ - total_distance_wrapped_ ) > 3.0f )
        {
            total_distance_ = total_distance_wrapped_ * 10;
        }
    }


    last_total_distance_wrapped_ = total_distance_wrapped_;
    int16_t encoder_phase = axis_->encoder_.pos_abs_ ;
    
        axis_->open_loop_encoder_pos_ = int16_t(total_distance_wrapped_ *32768/PI) ;
        axis_->encoder_erro_ =  axis_->open_loop_encoder_pos_ -  encoder_phase ;
        while(axis_->encoder_erro_ > 16384)
        {
            axis_->encoder_erro_ -= 32768;
        }

        while(axis_->encoder_erro_ < -16384)
        {
            axis_->encoder_erro_ += 32768;
        }
        
    

        // 计算标定点索引（编码器位置的高8位）
        uint8_t current_index = (axis_->encoder_.pos_abs_ & 0xffff) >> 8;

        // 更新标定数据
        if ((current_index != last_index || calibration_reset) && (!axis_->encoder_.config_.applyencoder_error_table)) {
            
            if(current_index < 256)
            {
                if(dir > 0)
                {
                    axis_->encoder_.positive_erro[current_index] = (int16_t)axis_->encoder_erro_;
                }
                else if(dir < 0)
                {
                    axis_->encoder_.negative_erro[current_index] = (int16_t)axis_->encoder_erro_;
                }

                float final_erro =  (axis_->encoder_.positive_erro[current_index] +  axis_->encoder_.negative_erro[current_index]);
                if(final_erro > 30000)
                {
                    final_erro -= 32768;
                }

                if(final_erro < -30000)
                {
                    final_erro += 32768;
                }

                axis_->encoder_.config_.encoder_error_table_[current_index] = (int16_t)axis_->encoder_erro_;
            }
            
            last_index = current_index;
            calibration_reset = false;
        
        }
        axis_->positive_erro_ = axis_->encoder_.positive_erro[current_index];
        axis_->negative_erro_ = axis_->encoder_.negative_erro[current_index];
        axis_->final_erro_ = axis_->encoder_.config_.encoder_error_table_[current_index];

        filter_error(axis_->encoder_.positive_erro,  axis_->encoder_.positive_erro_filter, 256, 8);
        filter_error(axis_->encoder_.negative_erro,  axis_->encoder_.negative_erro_filter, 256, 8);
        axis_->filter_err0_ = (axis_->encoder_.positive_erro_filter[current_index] + axis_->encoder_.negative_erro_filter[current_index]) /2;
        axis_->encoder_.encoder_error_filter_[current_index] = axis_->filter_err0_ ;
        last_total_distance_wrapped2_ =  axis_->encoder_.pos_abs_;


    timestamp_ = timestamp;
}
