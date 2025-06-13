#ifndef __ENCODER_HPP
#define __ENCODER_HPP

#include <cstdint>  // Add this for uint32_t
#include "component.hpp"
#include "interfaces.hpp"
#include "main.h"
#include "utils.hpp"



class Axis;


class Encoder : public ODriveIntf::EncoderIntf {
public:
    static constexpr uint32_t MODE_FLAG_ABS = 0x100;
    static constexpr uint32_t MODE_FLAG_485_ABS = 0x200;
    static constexpr int32_t HALF_CPR =  (1<<16) / 2;

    #define CPR_PER_GEAR_SECTOR (256*65536/25)   

    struct Config_t {
        Mode mode = MODE_SPI_ABS_RLS;
        bool use_index = false;
        bool pre_calibrated = false; // If true, this means the offset stored in
                                    // configuration is valid and does not need
                                    // be determined by run_offset_calibration.
                                    // In this case the encoder will enter ready
                                    // state as soon as the index is found.
        bool is_high_speed_encode_query_enabled = true;
        bool zero_count_on_find_idx = true;
        int32_t cpr = (16384 * 4);   // Default resolution of CUI-AMT102 encoder,
        int32_t offset = 0;        // Offset between encoder count and rotor electrical phase
        float offset_float = 0.0f; // Sub-count phase alignment offset
        bool enable_phase_interpolation = true; // Use velocity to interpolate inside the count state
        float calib_range = 0.002f; // Accuracy required to pass encoder cpr check
        float calib_scan_distance = 20.0f * M_PI; // rad electrical
        float calib_scan_omega = 2.0f * M_PI; // rad/s electrical
        float bandwidth = 2000.0f;
        bool ignore_illegal_hall_state = false; // dont error on bad states like 000 or 111

        int32_t GearboxOutputEncoder_cpr = (1<<16);
        int32_t Gearoffset = 0;
        int32_t direction =1;
        // custom setters
        Encoder* parent = nullptr;
        void set_use_index(bool value) { use_index = value; parent->set_idx_subscribe(); }
        void set_pre_calibrated(bool value) { pre_calibrated = value; parent->check_pre_calibrated(); }
        void set_bandwidth(float value) { bandwidth = value; parent->update_pll_gains(); }
        void set_is_high_speed_encode_query_enabled (bool value) { is_high_speed_encode_query_enabled = value; parent->set_spi_enable(); }

    };

    static constexpr uint16_t original_pos[256] = {
        0, 442, 680, 766, 932, 982, 1088, 1137, 1241, 1415, 1809, 2040, 2660, 3234, 3406, 3545,
        3607, 3716, 3769, 4021, 4245, 4962, 5250, 5526, 5962, 6045, 6305, 6377, 6504, 6552, 6730, 6861,
        7273, 7558, 7994, 8290, 8405, 8801, 8897, 9089, 9163, 9534, 9862, 10436, 10732, 11181, 11518, 11593,
        11786, 11842, 11954, 12034, 12483, 12774, 13252, 13502, 13877, 14303, 14405, 14744, 14868, 15152, 15370, 15760,
        16001, 16415, 16599, 17002, 17220, 17295, 17480, 17607, 17914, 18077, 18460, 18678, 18913, 19037, 19261, 19698,
        19858, 20244, 20454, 20712, 20817, 21105, 21328, 21794, 21979, 22356, 22571, 22681, 23075, 23254, 23466, 23532,
        23788, 23906, 24358, 24609, 25188, 25560, 25750, 26016, 26093, 26391, 26613, 27214, 27504, 27845, 28073, 28419,
        28666, 28703, 28789, 28925, 29347, 29709, 30379, 30650, 31025, 31118, 31319, 31423, 31463, 31792, 31926, 32375,
        32693, 33195, 33460, 33811, 33873, 34002, 34059, 34109, 34431, 34683, 34992, 35298, 35630, 35836, 36324, 36530,
        36724, 36793, 36845, 37146, 37557, 37955, 38280, 38825, 38938, 39178, 39256, 39367, 39501, 39602, 39902, 40057,
        40535, 40813, 41404, 41632, 41954, 42041, 42121, 42354, 42601, 43137, 43435, 44006, 44259, 44487, 44585, 44841,
        44948, 45286, 45579, 45739, 46210, 46495, 46946, 47102, 47255, 47427, 47646, 47775, 48191, 48587, 48805, 49328,
        49528, 49930, 50111, 50401, 50512, 50795, 50963, 51127, 51346, 51586, 51921, 52219, 52537, 52650, 52904, 52998,
        53316, 53514, 53744, 53995, 54409, 54709, 54838, 55265, 55472, 55790, 56029, 56271, 56379, 56747, 57292, 57577,
        58127, 58329, 58513, 58678, 58822, 58859, 59048, 59214, 59780, 60470, 60697, 60971, 61076, 61350, 61418, 61545,
        61604, 61820, 62065, 62606, 62942, 63267, 63638, 63731, 63906, 64048, 64120, 64151, 64262, 64461, 64996, 65336
    };
    static constexpr float coeff[256] = {
        0.5814f, 1.0798f, 2.9884f, 1.5482f, 5.1400f, 2.4245f, 5.2449f, 2.4712f,
        1.4770f, 0.6523f, 1.1126f, 0.4145f, 0.4477f, 1.4942f, 1.8489f, 4.1452f,
        2.3578f, 4.8491f, 1.0198f, 1.1473f, 0.3584f, 0.8924f, 0.9312f, 0.5894f,
        3.0964f, 0.9885f, 3.5694f, 2.0236f, 5.3542f, 1.4438f, 1.9618f, 0.6238f,
        0.9018f, 0.5894f, 0.8682f, 2.2348f, 0.6490f, 2.6771f, 1.3385f, 3.4730f,
        0.6927f, 0.7835f, 0.4477f, 0.8682f, 0.5724f, 0.7626f, 3.4267f, 1.3316f,
        4.5893f, 2.2946f, 3.2125f, 0.5724f, 0.8832f, 0.5377f, 1.0280f, 0.6853f,
        0.6033f, 2.5196f, 0.7581f, 2.0726f, 0.9049f, 1.1789f, 0.6590f, 1.0664f,
        0.6208f, 1.3967f, 0.6377f, 1.1789f, 3.4267f, 1.3892f, 2.0236f, 0.8371f,
        1.5767f, 0.6710f, 1.1789f, 1.0936f, 2.0726f, 1.1473f, 0.5881f, 1.6062f,
        0.6658f, 1.2238f, 0.9961f, 2.4476f, 0.8924f, 1.1525f, 0.5515f, 1.3892f,
        0.6817f, 1.1953f, 2.3364f, 0.6523f, 1.4358f, 1.2123f, 3.8939f, 1.0039f,
        2.1780f, 0.5686f, 1.0239f, 0.4439f, 0.6909f, 1.3526f, 0.9662f, 3.3377f,
        0.8624f, 1.1577f, 0.4276f, 0.8862f, 0.7537f, 1.1272f, 0.7428f, 1.0405f,
        6.9459f, 2.9884f, 1.8897f, 0.6090f, 0.7099f, 0.3836f, 0.9483f, 0.6853f,
        2.7634f, 1.2786f, 2.4712f, 6.4250f, 0.7812f, 1.9179f, 0.5724f, 0.8082f,
        0.5120f, 0.9698f, 0.7322f, 4.1452f, 1.9922f, 4.5088f, 5.1400f, 0.7981f,
        1.0198f, 0.8317f, 0.8399f, 0.7741f, 1.2476f, 0.5266f, 1.2476f, 1.3247f,
        3.7246f, 4.9423f, 0.8538f, 0.6253f, 0.6457f, 0.7908f, 0.4716f, 2.2743f,
        1.0708f, 3.2949f, 2.3153f, 1.9179f, 2.5446f, 0.8567f, 1.6581f, 0.5377f,
        0.9245f, 0.4349f, 1.1272f, 0.7981f, 2.9540f, 3.2125f, 1.1030f, 1.0405f,
        0.4795f, 0.8624f, 0.4501f, 1.0158f, 1.1272f, 2.6224f, 1.0039f, 2.4019f,
        0.7604f, 0.8771f, 1.6062f, 0.5456f, 0.9018f, 0.5698f, 1.6474f, 1.6797f,
        1.4942f, 1.1735f, 1.9922f, 0.6178f, 0.6490f, 1.1789f, 0.4914f, 1.2850f,
        0.6393f, 1.4199f, 0.8862f, 2.3153f, 0.9081f, 1.5298f, 1.5671f, 1.1735f,
        1.0708f, 0.7672f, 0.8624f, 0.8082f, 2.2743f, 1.0118f, 2.7340f, 0.8082f,
        1.2980f, 1.1174f, 1.0239f, 0.6208f, 0.8567f, 1.9922f, 0.6019f, 1.2415f,
        0.8082f, 1.0753f, 1.0620f, 2.3796f, 0.6984f, 0.4716f, 0.9018f, 0.4673f,
        1.2723f, 1.3967f, 1.5576f, 1.7847f, 6.9459f, 1.3598f, 1.5482f, 0.4541f,
        0.3725f, 1.1322f, 0.9380f, 2.4476f, 0.9380f, 3.7794f, 2.0236f, 4.3559f,
        1.1898f, 1.0490f, 0.4750f, 0.7649f, 0.7908f, 0.6927f, 2.7634f, 1.4686f,
        1.8099f, 3.5694f, 8.2903f, 2.3153f, 1.2915f, 0.4804f, 0.7559f, 0.7559f
    };
    Encoder(const EncoderHardwareConfig_t& hw_config,
            Config_t& config);
    
    void setup();
    void set_error(Error error);
    bool do_checks();

    void enc_index_cb();
    void set_idx_subscribe(bool override_enable = false);
    void update_pll_gains();
    void check_pre_calibrated();
    void set_spi_enable();
    void set_linear_count(int32_t count);
    void set_circular_count(int32_t count, bool update_offset);
    bool calib_enc_offset(float voltage_magnitude);

    bool run_index_search();
    bool run_direction_find();
    bool run_offset_calibration();
    void sample_now();
    bool update();


    int32_t apply_calibration(int32_t raw_pos) {
        // 找到最近的校准点
        uint8_t idx = 0;
        while (idx < 255 && original_pos[idx + 1] <= raw_pos) {
            idx++;
        }
        
        // 获取相邻的校准点

        int32_t calid_pos = 0;
        // 线性插值计算系数
        if(idx > 0)
        {
            // 计算在当前区间内的偏移量
            float delta = raw_pos - original_pos[idx];
            // 应用校准系数,使用当前区间的系数
            calid_pos = idx * 257 + (int32_t)(delta * coeff[idx]);
        }
        else
        {
           // calid_pos = 0 +  (raw_pos - original_pos[0]) * coeff[0];

        }
        
        // 应用校准系数
        return calid_pos;
    }

    const EncoderHardwareConfig_t& hw_config_;
    Config_t& config_;
    Axis* axis_ = nullptr; // set by Axis constructor

    Error error_ = ERROR_NONE;
    bool index_found_ = false;
    bool is_ready_ = false;
    int32_t shadow_count_ = 0;
    int32_t count_in_cpr_ = 0;
    int32_t GearboxOutputEncoder_count_in_cpr_ = 0;
    int32_t GearboxOutputEncoder_turns_ = 0;
    float GearboxOutputEncoder_counts = 0;
    int32_t gear_single_turn_abs_=0;
    int16_t gear_single_turn_abs_by_user_ = 0;
    float interpolation_ = 0.0f;
    OutputPort<float> phase_ = 0.0f;        // [count]
    OutputPort<float> phase_vel_ = 0.0f; // [rad/s]
    float GearboxOutputEncoder_phase_ = 0.0f;        // [count]
    float pos_estimate_counts_ = 0.0f;  // [count]
    float pos_cpr_counts_ = 0.0f;  // [count]
    float vel_estimate_counts_ = 0.0f;  // [count/s]
    float pll_kp_ = 0.0f;   // [count/s / count]
    float pll_ki_ = 0.0f;   // [(count/s^2) / count]
    float gear_pll_kp_ = 0.0f;
    float gear_pll_ki_ = 0.0f;
    float calib_scan_response_ = 0.0f; // debug report from offset calib
    int32_t pos_abs_ = 0;
    int32_t sencond_pos_abs_ = 0;
    float spi_error_rate_ = 0.0f;

    int32_t sector_ = 0;
    uint16_t motor_pos_in_sector_ = 0;
    int32_t hybrid_position_ = 0;

    uint8_t mt600_reg_value_ = 192; // default value for MT600 encoder 199

    OutputPort<float> pos_estimate_ = 0.0f; // [turn]
    OutputPort<float> vel_estimate_ = 0.0f; // [turn/s]

    float gear_vel_estimate_rad_ = 0.0f; // [rad/s] 
    int16_t gear_vel_estimate_rad_pu_q11_ =0 ;

    int32_t q_vel_estimate_= 0;
    float pos_cpr_ = 0.0f;      // [turn]
    float pos_circular_ = 0.0f; // [turn]

    float gearboxpos_ = 0;
    int16_t gearboxpos_rad_pu_q15_ = 0;
    
    bool pos_estimate_valid_ = false;
    bool vel_estimate_valid_ = false;
    
    float cpr_inverse_ = 1.0f/1000;
    float GearboxOutputEncoder_cpr_inverse_ = 1.0f/(1<<16);

    float gear_pos_cpr_counts_ = 0.0f;
    float gear_vel_estimate_counts_ = 0.0f;
    float gear_vel_estimate_ = 0.0f;
    float gear_outside_vel_estimate_rad_ = 0.0f;
    float gear_boxpos_rad_ = 0.0f;
    float pos_estimate_rad_ = 0.0f; // [rad]
    int16_t pos_estimate_rad_pu_q15_ = 0; // [rad]

    int16_t tim_cnt_sample_ = 0; // 
    // Updated by low_level pwm_adc_cb
    uint8_t hall_state_ = 0x0; // bit[0] = HallA, .., bit[2] = HallC
    float sincos_sample_s_ = 0.0f;
    float sincos_sample_c_ = 0.0f;

    bool abs_spi_init();
    bool abs_485_init();
    bool abs_start_transaction();
    bool abs_spi_start_transaction();
    bool abs_485_start_transaction();
    void abs_spi_cb();
    void abs_spi_cs_pin_init();
    void abs_485_cs_pin_init();
    void set_cs_high(void);
    void set_cs_low(void);

    uint8_t abs_spi_dma_tx_[4] = {0x00,0x00,0x00,0x00};
    uint8_t abs_spi_dma_rx_[4];

    uint8_t GearboxOutputEncoder_spi_dma_tx_[6] = {0xA0,0x03,0x00,0x00,0x00,0x00};
    uint8_t GearboxOutputEncoder_spi_dma_rx_[6];

    uint8_t abs_485_dma_tx_[4] = {0xA6,0x00,0x00,0x00};
    uint8_t abs_485_dma_rx_[7];

    bool abs_spi_pos_updated_ = false;
    uint32_t first_init_cnt_ =500;

    Mode mode_ = MODE_SPI_ABS_RLS;

    GPIO_TypeDef* motor_spi_cs_port_;
    uint16_t motor_spi_cs_pin_;

    GPIO_TypeDef* GearboxOutputEncoder_spi_cs_port_;
    uint16_t GearboxOutputEncoder_spi_cs_pin_;

    void set_zero_pos (void) { pos_estimate_counts_ = shadow_count_ ;  }
    void update_mt600_reg(uint8_t reg_value);
    uint32_t abs_spi_cr1;
    uint32_t abs_spi_cr2;
    uint32_t raw_data1_ = 0;
    constexpr float getCoggingRatio(){
        return 1.0f / 3600.0f;
    }
};

#endif // __ENCODER_HPP
