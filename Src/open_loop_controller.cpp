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
    error_mean_ = 0;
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
        error_mean_ += filter_error[i] / n_ticks;
	}
    for (int i = 0; i < n_ticks; i++)
	{
		//filter_error[i] += error_mean_;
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
    
    int16_t phase_increment_q16 = (int16_t)(phase_vel * dt * 32768.0f / M_PI);
    q16_phase_ += phase_increment_q16;  // 自动溢出包装到±π

    phase_ = (float)q16_phase_ * M_PI / 32768.0f;


    q32_total_distance_ += phase_increment_q16;
    total_distance_ = q32_total_distance_ * M_PI / 32768.0f;

    q32_total_distance_no_wrap_ += phase_increment_q16;
    total_distance_no_wrap_ = q32_total_distance_no_wrap_ * M_PI / 32768.0f;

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
    
    if(wrapped_enabled_ == true)
    {
        if(q32_total_distance_> 65536*10 )
        {
            q32_total_distance_ = q16_phase_;
        }
        if(q32_total_distance_ < -65536*10 )
        {
            q32_total_distance_ = q16_phase_;
        }

    }


    total_distance_wrapped_ = q32_total_distance_ / 10.f;


    last_total_distance_wrapped_ = total_distance_wrapped_;
    
    
        axis_->open_loop_encoder_pos_ = int16_t(total_distance_wrapped_ );
        axis_->encoder_erro_ =  axis_->open_loop_encoder_pos_ -  axis_->encoder_.pos_abs_ ;
        if(axis_->encoder_erro_ > 16384)
        {
            axis_->encoder_erro_ -= 32768;
        }

        if(axis_->encoder_erro_ < -16384)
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

                axis_->final_erro_ =  ((axis_->encoder_.positive_erro[current_index] +  axis_->encoder_.negative_erro[current_index]))/2;
                if(axis_->final_erro_ > 30000)
                {
                axis_->final_erro_ -= 32768;
                }

                if(axis_->final_erro_ < -30000)
                {
                axis_->final_erro_ += 32768;
                }

            //   axis_->encoder_.config_.encoder_error_table_[current_index] =  (int16_t)axis_->encoder_erro_;
             axis_->encoder_.combined_erro[current_index] =  (int16_t)axis_->final_erro_;
             filter_error(axis_->encoder_.combined_erro,  axis_->encoder_.config_.encoder_error_table_, 256, 2);
            

            }
            
            last_index = current_index;
            calibration_reset = false;
        
        }

        if(axis_->encoder_.config_.applyencoder_error_table == true)
        {
                        // ✅ 检查编码器误差表的有效性
            int16_t min_error = INT16_MAX;
            int16_t max_error = INT16_MIN;
                        // ✅ 遍历误差表找到最大值和最小值
            for (int i = 0; i < 256; i++) {
                
                int16_t error_value = axis_->encoder_.config_.encoder_error_table_[i];
                
                // 跳过未初始化的值（假设0为未初始化）
                if (error_value == 0) {
                    continue;
                }
                
                if (error_value < min_error) {
                    min_error = error_value;
                }
                if (error_value > max_error) {
                    max_error = error_value;
                }
            }

            if (max_error - min_error > 1000) {
                // ✅ 误差范围过大，说明编码器误差表无效
                axis_->encoder_.config_.applyencoder_error_table = false;
            }

              axis_->encoder_.set_error(Encoder::ERROR_NOISE);

        }

        axis_->positive_erro_ = axis_->encoder_.positive_erro[current_index];
        axis_->negative_erro_ = axis_->encoder_.negative_erro[current_index];
        axis_->filter_erro_ = axis_->encoder_.config_.encoder_error_table_[current_index];
        last_total_distance_wrapped2_ =  axis_->encoder_.pos_abs_;


    timestamp_ = timestamp;
}
