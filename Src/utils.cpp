
#include <cmsis_os.h>
#include <float.h>
#include <math.h>
#include "stm32g4xx_hal.h"
#include "stm32g4xx_ll_cordic.h"
#include <utils.hpp>
#include "main.h"
// poly = x
const uint8_t crcTable[256] = {
    0x00, 0x97, 0xB9, 0x2E, 0xE5, 0x72, 0x5C, 0xCB, 0x5D, 0xCA, 0xE4, 0x73, 0xB8, 0x2F, 0x01, 0x96, 0xBA, 0x2D, 0x03, 0x94,
    0x5F, 0xC8, 0xE6, 0x71, 0xE7, 0x70, 0x5E, 0xC9, 0x02, 0x95, 0xBB, 0x2C, 0xE3, 0x74, 0x5A, 0xCD, 0x06, 0x91, 0xBF, 0x28, 0xBE,
    0x29, 0x07, 0x90, 0x5B, 0xCC, 0xE2, 0x75, 0x59, 0xCE, 0xE0, 0x77, 0xBC, 0x2B, 0x05, 0x92, 0x04, 0x93, 0xBD, 0x2A, 0xE1, 0x76,
    0x58, 0xCF, 0x51, 0xC6, 0xE8, 0x7F, 0xB4, 0x23, 0x0D, 0x9A, 0x0C, 0x9B, 0xB5, 0x22, 0xE9, 0x7E, 0x50, 0xC7, 0xEB, 0x7C, 0x52,
    0xC5, 0x0E, 0x99, 0xB7, 0x20, 0xB6, 0x21, 0x0F, 0x98, 0x53, 0xC4, 0xEA, 0x7D, 0xB2, 0x25, 0x0B, 0x9C, 0x57, 0xC0, 0xEE, 0x79,
    0xEF, 0x78, 0x56, 0xC1, 0x0A, 0x9D, 0xB3, 0x24, 0x08, 0x9F, 0xB1, 0x26, 0xED, 0x7A, 0x54, 0xC3, 0x55, 0xC2, 0xEC, 0x7B, 0xB0,
    0x27, 0x09, 0x9E, 0xA2, 0x35, 0x1B, 0x8C, 0x47, 0xD0, 0xFE, 0x69, 0xFF, 0x68, 0x46, 0xD1, 0x1A, 0x8D, 0xA3, 0x34, 0x18, 0x8F,
    0xA1, 0x36, 0xFD, 0x6A, 0x44, 0xD3, 0x45, 0xD2, 0xFC, 0x6B, 0xA0, 0x37, 0x19, 0x8E, 0x41, 0xD6, 0xF8, 0x6F, 0xA4, 0x33, 0x1D,
    0x8A, 0x1C, 0x8B, 0xA5, 0x32, 0xF9, 0x6E, 0x40, 0xD7, 0xFB, 0x6C, 0x42, 0xD5, 0x1E, 0x89, 0xA7, 0x30, 0xA6, 0x31, 0x1F, 0x88,
    0x43, 0xD4, 0xFA, 0x6D, 0xF3, 0x64, 0x4A, 0xDD, 0x16, 0x81, 0xAF, 0x38, 0xAE, 0x39, 0x17, 0x80, 0x4B, 0xDC, 0xF2, 0x65, 0x49,
    0xDE, 0xF0, 0x67, 0xAC, 0x3B, 0x15, 0x82, 0x14, 0x83, 0xAD, 0x3A, 0xF1, 0x66, 0x48, 0xDF, 0x10, 0x87, 0xA9, 0x3E, 0xF5, 0x62,
    0x4C, 0xDB, 0x4D, 0xDA, 0xF4, 0x63, 0xA8, 0x3F, 0x11, 0x86, 0xAA, 0x3D, 0x13, 0x84, 0x4F, 0xD8, 0xF6, 0x61, 0xF7, 0x60, 0x4E,
    0xD9, 0x12, 0x85, 0xAB, 0x3C};

uint8_t calcCRC(uint8_t* buffer, uint8_t length) {
    uint8_t temp = *buffer++;
    while (--length) {
        temp = *buffer++ ^ crcTable[temp];
    }

    return crcTable[temp];
}

/* Private defines ------------------------------------------------------------*/

/* @brief The float number 1.0 equal to 32768 ; represents the vector from center to an angle of the hexagon. */
#define    OVM_ONE_POINT_ZERO     ((int32_t)32768)
#define    OVM_GAIN_ARRAY_SIZE    ((int32_t)192)
#define    OVM_GAMMA_ARRAY_SIZE   ((int32_t)100)
#define    OVM_GAMMA_ARRAY_OFFSET ((int32_t)92)
#define    OVM_VREF_MODE1_START   ((int32_t)29717)
#define    OVM_VREF_MODE2_START   ((int32_t)31186)
#define    OVM_VREF_MODE2_END     ((int32_t)32768)
#define    OVM_VREF_INDEX_STEP    ((int32_t)16)
#define    OVM_1_DIV_SQRT3        ((int32_t)18919)
#define    OVM_1_DIV_PI           ((int32_t)10430)
#define    OVM_PI_DIV_6           ((int32_t)17157)
#define    OVM_3_DIV_PI           ((int32_t)31291)
#define    OVM_SQRT3              ((int32_t)56754)


/** @addtogroup MCSDK
  * @{
  */

/** @addtogroup pwm_curr_fdbk 
  * 
  * @{
  */

/* Private variables ----------------------------------------------------------*/

/**
 * @brief Vector modules T1 and T2. Specified in @ref overmodulation.md 
 */
typedef struct
{
  int32_t T1;
  int32_t T2;
} Vector_Time_t;

/**
 * @brief Overmodulation modes. Specified in @ref overmodulation.md
 */
typedef enum
{
  OVM_LINEAR = 0,   /**< Linear mode. */
  OVM_1 = 1,        /**< Overmodulation mode 1. */
  OVM_2 = 2,        /**< Overmodulation mode 2. */
  OVM_ERROR = 3     /**< Error output. */
} OVM_Mode_t;

 /*
  * @brief Recalculates vectors T1 and T2 stored in @p time structure,
  *        depending on the overmodulation @p mode and @p gamma gain. 
  * 
  * @retval New values of T1 & T2.
  */
static Vector_Time_t PWMC_RecalcT1T2_OVM(Vector_Time_t time, OVM_Mode_t mode, int16_t gamma)
{
  int32_t sum_t1_t2;
  int32_t offset;
  int32_t gain;
  int32_t t1_temp;
  Vector_Time_t time_prime;

  time_prime.T1 = 0;
  time_prime.T2 = 0;

  if ((OVM_LINEAR == mode) || (OVM_1 == mode))
  {
    sum_t1_t2 = time.T1 + time.T2;

    if (sum_t1_t2 > OVM_ONE_POINT_ZERO)
    {
      time_prime.T1 = ((time.T1 * OVM_ONE_POINT_ZERO) / sum_t1_t2);
      time_prime.T2 = OVM_ONE_POINT_ZERO - time_prime.T1;
    }
    else
    {
      time_prime.T1 = time.T1;
      time_prime.T2 = time.T2;
    }
  }
  else if (OVM_2 == mode)
  {
    if (time.T1 > OVM_ONE_POINT_ZERO)
    {
      time_prime.T1 = OVM_ONE_POINT_ZERO;
      time_prime.T2 = 0;
    }
    else if (time.T2 > OVM_ONE_POINT_ZERO)
    {
      time_prime.T1 = 0;
      time_prime.T2 = OVM_ONE_POINT_ZERO;
    }
    else
    {
      offset = (OVM_3_DIV_PI * gamma) / OVM_ONE_POINT_ZERO;
      gain = (OVM_PI_DIV_6 * OVM_ONE_POINT_ZERO) / (OVM_PI_DIV_6 - gamma);

      sum_t1_t2 = time.T1 + time.T2;
      sum_t1_t2 = ((0 == sum_t1_t2) ? 1 : sum_t1_t2);
      t1_temp = (time.T1 * OVM_ONE_POINT_ZERO) / sum_t1_t2;
      t1_temp = t1_temp - offset;
      if (t1_temp < 0)
      {
        t1_temp = 0;
      }
      else
      {
        /* Nothing to do */
      }
      if (gain > OVM_ONE_POINT_ZERO)
      {
        gain = gain / OVM_ONE_POINT_ZERO;
        time_prime.T1 = t1_temp * gain;
      }
      else
      {
        time_prime.T1 = (t1_temp * gain) / OVM_ONE_POINT_ZERO;
      }
      if (time_prime.T1 > OVM_ONE_POINT_ZERO)
      {
        time_prime.T1 = OVM_ONE_POINT_ZERO;
      }
      else
      {
        /* Nothing to do */
      }
      time_prime.T2 = OVM_ONE_POINT_ZERO - time_prime.T1;
    }
  }
  else  /* Error mode output 0 to protect */
  {
    time_prime.T1 = 0;
    time_prime.T2 = 0;
  }
  return (time_prime);
}



int SVM(float alpha, float beta, float* tA, float* tB, float* tC, uint8_t *sector) {
    int Sextant;
    const float VOLTAGE_LIMIT_FACTOR = 0.98f;
  /* Private variables ----------------------------------------------------------*/
  /* Overmodulation gain array */
  static const uint16_t aOVMGain[OVM_GAIN_ARRAY_SIZE]={\
  31291,31291,31293,31295,31298,31300,31302,31306,31309,31314,\
  31319,31322,31328,31334,31338,31344,31350,31357,31364,31371,\
  31379,31386,31394,31402,31410,31419,31427,31439,31448,31457,\
  31470,31479,31492,31502,31515,31526,31539,31554,31568,31579,\
  31594,31609,31624,31639,31655,31675,31691,31707,31728,31745,\
  31766,31783,31805,31827,31845,31868,31891,31914,31942,31966,\
  31990,32019,32044,32074,32104,32134,32165,32202,32233,32271,\
  32303,32341,32386,32425,32470,32516,32562,32609,32662,32716,\
  32777,32838,32907,32982,33059,33144,33236,33343,33466,33612,\
  33797,34106,34463,34507,34551,34596,34640,34684,34729,34779,\
  34824,34869,34920,34971,35017,35068,35120,35178,35230,35282,\
  35340,35392,35451,35509,35568,35627,35686,35752,35811,35877,\
  35943,36009,36075,36148,36214,36287,36360,36434,36507,36581,\
  36661,36742,36822,36903,36990,37078,37159,37253,37342,37436,\
  37531,37627,37729,37831,37933,38042,38152,38261,38378,38495,\
  38612,38736,38860,38991,39122,39261,39399,39545,39691,39844,\
  40004,40165,40332,40507,40682,40871,41061,41264,41469,41680,\
  41906,42139,42387,42649,42911,43188,43488,43801,44137,44487,\
  44866,45275,45713,46195,46715,47300,47958,48720,49629,50759,\
  52346,56660,\
  };

  /* Overmodulation gamma array */
  static const int16_t aOVMGamma[OVM_GAMMA_ARRAY_SIZE]={\
  52,154,255,354,453,551,648,757,852,947,\
  1052,1157,1249,1352,1454,1566,1666,1765,1875,1972,\
  2079,2186,2291,2395,2499,2612,2713,2824,2934,3042,\
  3150,3266,3372,3486,3599,3711,3821,3931,4049,4166,\
  4281,4395,4517,4637,4748,4875,4992,5115,5238,5359,\
  5487,5614,5739,5870,6000,6129,6263,6396,6528,6665,\
  6800,6941,7080,7224,7367,7514,7659,7809,7963,8115,\
  8272,8432,8590,8757,8922,9096,9268,9442,9624,9809,\
  10001,10200,10395,10597,10810,11028,11255,11487,11731,11987,\
  12254,12539,12835,13158,13507,13895,14335,14853,15530,17125,\
  };

    // 转换为Q15格式
    int32_t wUAlpha = (int32_t)(alpha * 32768.0f);
    int32_t wUBeta = (int32_t)(beta * 32768.0f);

    // 计算调制深度
    int32_t vref = (int32_t)MCM_Sqrt((wUAlpha * wUAlpha + wUBeta * wUBeta));
    
    OVM_Mode_t ovm_mode_flag;
    int32_t gain = OVM_ONE_POINT_ZERO;
    int32_t gama = 0;
    int16_t index;

    if (vref < OVM_VREF_MODE1_START)      /* Linear range */
    {
      ovm_mode_flag = OVM_LINEAR;
    }
    else if (vref < OVM_VREF_MODE2_START) /* OVM mode 1 range */
    {
      index = (int16_t)((vref - OVM_VREF_MODE1_START) / OVM_VREF_INDEX_STEP);
      if (index >= OVM_GAIN_ARRAY_SIZE) index = OVM_GAIN_ARRAY_SIZE - 1;
      if (index < 0) index = 0;
      gain = (int32_t)aOVMGain[index];
      wUAlpha = (wUAlpha * gain) >> 15; // Q15 to Q16 conversion
      wUBeta = (wUBeta * gain) >> 15;
      ovm_mode_flag = OVM_1;
    }
    else if (vref < OVM_VREF_MODE2_END)  /* OVM mode 2 range */
    {
      index = (int16_t)((vref - OVM_VREF_MODE1_START) / OVM_VREF_INDEX_STEP);
      if (index >= OVM_GAIN_ARRAY_SIZE) index = OVM_GAIN_ARRAY_SIZE - 1;
      if (index < 0) index = 0;
      gain = (int32_t)aOVMGain[index];
      wUAlpha = (wUAlpha * gain) >> 15; // Q15 to Q16 conversion
      wUBeta = (wUBeta * gain) >> 15;
      if (index > OVM_GAMMA_ARRAY_OFFSET)
      {
        gama = aOVMGamma[index - OVM_GAMMA_ARRAY_OFFSET];
      }
      else
      {
        gama = aOVMGamma[0];
      }
      ovm_mode_flag = OVM_2;
    }
    else      /* Out of OVM mode 2 range only a protection to prevent the code to a undefined branch */
    {
      wUAlpha = 0;
      wUBeta = 0;
      ovm_mode_flag = OVM_ERROR;
    }

    Vector_Time_t vector_time;

        // 应该使用处理后的值
    alpha = (float)wUAlpha * 0.00003051757f;
    beta = (float)wUBeta  * 0.00003051757f;

    if (beta >= 0.0f) {
        if (alpha >= 0.0f) {
            // quadrant I
            if (one_by_sqrt3 * beta > alpha)
                Sextant = 2;  // sextant v2-v3
            else
                Sextant = 1;  // sextant v1-v2

        } else {
            // quadrant II
            if (-one_by_sqrt3 * beta > alpha)
                Sextant = 3;  // sextant v3-v4
            else
                Sextant = 2;  // sextant v2-v3
        }
    } else {
        if (alpha >= 0.0f) {
            // quadrant IV
            if (-one_by_sqrt3 * beta > alpha)
                Sextant = 5;  // sextant v5-v6
            else
                Sextant = 6;  // sextant v6-v1
        } else {
            // quadrant III
            if (one_by_sqrt3 * beta > alpha)
                Sextant = 4;  // sextant v4-v5
            else
                Sextant = 5;  // sextant v5-v6
        }
    }

     *sector = Sextant;

    switch (Sextant) {
        // sextant v1-v2
        case 1: {
            // Vector on-times
            float t1 = alpha - one_by_sqrt3 * beta;
            float t2 = two_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t1 * 32768.0f);
            vector_time.T2 = (int32_t)(t2 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t1 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t2 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            // PWM timings
            *tC = (1.0f - t1 - t2) * 0.5f;
            *tB = *tC + t2;
            *tA = *tB + t1;
        } break;

        // sextant v2-v3
        case 2: {
            // Vector on-times
            float t2 = alpha + one_by_sqrt3 * beta;
            float t3 = -alpha + one_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t2 * 32768.0f);
            vector_time.T2 = (int32_t)(t3 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t2 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t3 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;

            // PWM timings
            *tC = (1.0f - t2 - t3) * 0.5f;
            *tA = *tC + t2;
            *tB = *tA + t3;
        } break;

        // sextant v3-v4
        case 3: {
            // Vector on-times
            float t3 = two_by_sqrt3 * beta;
            float t4 = -alpha - one_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t3 * 32768.0f);
            vector_time.T2 = (int32_t)(t4 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t3 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t4 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            // PWM timings
            *tA = (1.0f - t3 - t4) * 0.5f;
            *tC = *tA + t4;
            *tB = *tC + t3;
        } break;

        // sextant v4-v5
        case 4: {
            // Vector on-times
            float t4 = -alpha + one_by_sqrt3 * beta;
            float t5 = -two_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t4 * 32768.0f);
            vector_time.T2 = (int32_t)(t5 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t4 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t5 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            // PWM timings
            *tA = (1.0f - t4 - t5) * 0.5f;
            *tB = *tA + t4;
            *tC = *tB + t5;
        } break;

        // sextant v5-v6
        case 5: {
            // Vector on-times
            float t5 = -alpha - one_by_sqrt3 * beta;
            float t6 = alpha - one_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t5 * 32768.0f);
            vector_time.T2 = (int32_t)(t6 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t5 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t6 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;

            // PWM timings
            *tB = (1.0f - t5 - t6) * 0.5f;
            *tA = *tB + t6;
            *tC = *tA + t5;
        } break;

        // sextant v6-v1
        case 6: {
            // Vector on-times
            float t6 = -two_by_sqrt3 * beta;
            float t1 = alpha + one_by_sqrt3 * beta;

            vector_time.T1 = (int32_t)(t6 * 32768.0f);
            vector_time.T2 = (int32_t)(t1 * 32768.0f);
            vector_time = PWMC_RecalcT1T2_OVM(vector_time, ovm_mode_flag, gama);

            t6 = (float)vector_time.T1 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            t1 = (float)vector_time.T2 * VOLTAGE_LIMIT_FACTOR * 0.00003051757f;
            // PWM timings
            *tB = (1.0f - t6 - t1) * 0.5f;
            *tC = *tB + t6;
            *tA = *tC + t1;
        } break;
    }

    // if any of the results becomes NaN, result_valid will evaluate to false
    int result_valid =
        *tA >= 0.0f && *tA <= 1.0f && *tB >= 0.0f && *tB <= 1.0f && *tC >= 0.0f && *tC <= 1.0f;
    return result_valid ? 0 : -1;
}


// based on https://math.stackexchange.com/a/1105038/81278
float fast_atan2(float y, float x) {
    // a := min (|x|, |y|) / max (|x|, |y|)
    float abs_y = fabsf(y);
    float abs_x = fabsf(x);
    // inject FLT_MIN in denominator to avoid division by zero
    float a = MACRO_MIN(abs_x, abs_y) / (MACRO_MAX(abs_x, abs_y) + FLT_MIN);
    // s := a * a
    float s = a * a;
    // r := ((-0.0464964749 * s + 0.15931422) * s - 0.327622764) * s * a + a
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    // if |y| > |x| then r := 1.57079637 - r
    if (abs_y > abs_x)
        r = 1.57079637f - r;
    // if x < 0 then r := 3.14159274 - r
    if (x < 0.0f)
        r = 3.14159274f - r;
    // if y < 0 then r := -r
    if (y < 0.0f)
        r = -r;

    return r;
}

// Evaluate polynomials using Fused Multiply Add intrisic instruction.
// coeffs[0] is highest order, as per numpy.polyfit
// p(x) = coeffs[0] * x^deg + ... + coeffs[deg], for some degree "deg"
float horner_fma(float x, const float* coeffs, size_t count) {
    float result = 0.0f;
    for (size_t idx = 0; idx < count; ++idx)
        result = fmaf(result, x, coeffs[idx]);
    return result;
}

// Modulo (as opposed to remainder), per https://stackoverflow.com/a/19288271
int mod(int dividend, int divisor) {
    int r = dividend % divisor;
    return (r < 0) ? (r + divisor) : r;
}

// @brief: Returns how much time is left until the deadline is reached.
// If the deadline has already passed, the return value is 0 (except if
// the deadline is very far in the past)
uint32_t deadline_to_timeout(uint32_t deadline_ms) {
    uint32_t now_ms = (uint32_t)((1000ull * (uint64_t)osKernelSysTick()) / osKernelSysTickFrequency);
    uint32_t timeout_ms = deadline_ms - now_ms;
    return (timeout_ms & 0x80000000) ? 0 : timeout_ms;
}

// @brief: Converts a timeout to a deadline based on the current time.
uint32_t timeout_to_deadline(uint32_t timeout_ms) {
    uint32_t now_ms = (uint32_t)((1000ull * (uint64_t)osKernelSysTick()) / osKernelSysTickFrequency);
    return now_ms + timeout_ms;
}

// @brief: Returns a non-zero value if the specified system time (in ms)
// is in the future or 0 otherwise.
// If the time lies far in the past this may falsely return a non-zero value.
int is_in_the_future(uint32_t time_ms) {
    return deadline_to_timeout(time_ms);
}

// @brief: Returns number of microseconds since system startup
uint32_t micros(void) {
    register uint32_t ms, cycle_cnt;
    do {
        ms = HAL_GetTick();
        cycle_cnt = TIM_TIME_BASE->CNT;
    } while (ms != HAL_GetTick());

    return (ms * 1000) + cycle_cnt;
}

// @brief: Busy wait delay for given amount of microseconds (us)
void delay_us(uint32_t us) {
    uint32_t start = micros();
    while (micros() - start < (uint32_t)us) {
        __ASM("nop");
    }
}

int32_t fsgn(float num) {
    if (num > 0.0f) {
        return 1;
    } else if (num < 0.0f) {
        return -1;
    } else {
        return 0;
    }
}

int32_t saturation(int32_t num, int32_t min, int32_t max) 
{
    if (num > max) {
        return max;
    } else if (num < min) {
        return min;
    } else {
        return num;
    }
}


void initNotchFilter(NotchFilter* filter, float frequency, float sampleRate, float bandwidth) {
    float w0 = 2 * M_PI * frequency / sampleRate;
    filter->w0 = w0;
    filter->r = 1 - bandwidth / 2;
    filter->r = our_arm_sin_f32(w0) / (2*bandwidth);
    float cosw0 = our_arm_cos_f32(w0);

    (void)cosw0;
    // filter->b1 = -2 * cosw0;
    // filter->b2 = 1;
    // filter->a1 = -2 * filter->r * cosw0;
    // filter->a2 = filter->r * filter->r;
    // filter->a2 = 1.0f - 2*filter->r ;
    filter->b1 = -1.9996150f;//-1.99975573206256f;
    filter->b2 = 1.0f;
    filter->a1 = -1.9686884f;
    filter->a2 = 0.9690674f;

    filter->x1 = filter->x2 = filter->y1 = filter->y2 = 0;
}

float applyNotchFilter(NotchFilter* filter, float input) {
    float output = input + filter->b1 * filter->x1 + filter->b2 * filter->x2
                   - filter->a1 * filter->y1 - filter->a2 * filter->y2;
    
    filter->x2 = filter->x1;
    filter->x1 = input;
    filter->y2 = filter->y1;
    filter->y1 = output;
    
    return output;
}


constexpr float INV_2_POW_15 = 1.0f / 32768.0f;  // 1/2^15
constexpr float INV_2_POW_16 = 1.0f / 65536.0f;  // 1/2^31
constexpr float PI_BY_2_POWER_31 ( 2147483648.0f / M_PI); // π / 2^31
constexpr float INV_2_POW_31 = 1.0f / 2147483648.0f; // 1/2^31


void cordic_sin_cos(float theta,float *sin,float *cos)
{
 
    int32_t angle = (int32_t)( PI_BY_2_POWER_31 * theta); // Convert angle to Q1.31 format
    
    // Configure CORDIC for sine/cosine calculation
    LL_CORDIC_Config(CORDIC, 
                     LL_CORDIC_FUNCTION_COSINE,
                     LL_CORDIC_PRECISION_6CYCLES,
                     LL_CORDIC_SCALE_0,
                     LL_CORDIC_NBWRITE_1,
                     LL_CORDIC_NBREAD_2,
                     LL_CORDIC_INSIZE_32BITS,
                     LL_CORDIC_OUTSIZE_32BITS);
    
    // Write input data
    LL_CORDIC_WriteData(CORDIC, angle);
    
    // Read results in Q1.31 format
    int32_t cos_theta = LL_CORDIC_ReadData(CORDIC);  // cosine
    int32_t sin_theta = LL_CORDIC_ReadData(CORDIC);  // sine
    
    // Convert Q1.31 to float
    *cos = (float)(cos_theta>>15) * INV_2_POW_16; // Q1.31 to float conversion
    *sin = (float)(sin_theta >>15) * INV_2_POW_16; // Q1.31 to float conversion

}


void test_svm(float mod_q, float mod_d, float* theta, float *ta, float *tb, float *tc) 
{
    // // Convert theta to Q1.31 format
    // int32_t angle = (int32_t)(*theta * 2147483648.0f / M_PI);
    
    // // Configure CORDIC for sine/cosine calculation
    // LL_CORDIC_Config(CORDIC, 
    //                  LL_CORDIC_FUNCTION_COSINE,
    //                  LL_CORDIC_PRECISION_6CYCLES,
    //                  LL_CORDIC_SCALE_0,
    //                  LL_CORDIC_NBWRITE_1,
    //                  LL_CORDIC_NBREAD_2,
    //                  LL_CORDIC_INSIZE_32BITS,
    //                  LL_CORDIC_OUTSIZE_32BITS);
    
    // // Write input data
    // LL_CORDIC_WriteData(CORDIC, angle);
    
    // // Read results in Q1.31 format
    // int32_t cos_theta = LL_CORDIC_ReadData(CORDIC);  // cosine
    // int32_t sin_theta = LL_CORDIC_ReadData(CORDIC);  // sine
    float c_p,s_p;
    cordic_sin_cos(*theta, &s_p, &c_p);
    // Convert Q1.31 to float

    
    // Inverse Park transform
    float mod_alpha = c_p * mod_d - s_p * mod_q;    // α = d*cos(θ) - q*sin(θ)
    float mod_beta  = c_p * mod_q + s_p * mod_d;    // β = q*cos(θ) + d*sin(θ)
    
    // Calculate PWM duty cycles
    //SVM(mod_alpha, mod_beta, ta, tb, tc);
    
    // Wrap angle to [-π, π]
    *theta = wrap_pm_pi(*theta);
}

#include "stm32g4xx_ll_cordic.h"

void clark_park(float *iq, float *id, float theta, float ia, float ib)
{
 
    float c_p,s_p;
    cordic_sin_cos(theta, &s_p, &c_p);
    // Clarke transform (abc -> αβ)
    float i_alpha = ia;
    float i_beta = (ia + 2.0f * ib) * one_by_sqrt3;
    
    // Park transform (αβ -> dq)
    *id = i_alpha * c_p + i_beta * s_p;
    *iq = -i_alpha * s_p + i_beta * c_p;
}