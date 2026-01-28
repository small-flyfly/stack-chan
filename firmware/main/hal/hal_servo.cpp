/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"
#include <stackchan/stackchan.h>
#include <smooth_ui_toolkit.hpp>
#include <mooncake_log.h>
#include <settings.h>
#include <driver/ledc.h>
#include <driver/gpio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

using namespace smooth_ui_toolkit;
using namespace stackchan::motion;

// LEDC 配置
#define SERVO_PWM_FREQ_HZ       50    // 标准 50Hz（舵机要求）
#define SERVO_PWM_RESOLUTION     10    // 10-bit resolution (0-1023)
#define SERVO_PWM_TIMER         LEDC_TIMER_0
#define SERVO_PWM_MODE          LEDC_LOW_SPEED_MODE

// 脉宽范围（微秒）
#define SERVO_PULSE_MIN_US      500   // 0度
#define SERVO_PULSE_MAX_US      2500  // 180度
#define SERVO_PULSE_CENTER_US   1500  // 90度

// 周期（微秒）
#define SERVO_PERIOD_US         20000  // 50Hz = 20ms

class PwmServo : public Servo {
public:
    static inline const std::string _tag = "PwmServo";

    PwmServo(gpio_num_t pin, Vector2i angleLimit, const std::string& settingNs, const std::string& zeroPosKey)
        : _pin(pin), _setting_ns(settingNs), _zero_pos_key(zeroPosKey)
    {
        set_angle_limit(angleLimit);

        Settings settings(_setting_ns, false);
        _zero_pos = settings.GetInt(_zero_pos_key, 90);

        // mclog::tagInfo(_tag, "pin: {} get zero pos: {} from settings, angle limit: [{}, {}]",
        //                (int)_pin, _zero_pos, angleLimit.x, angleLimit.y);

        _init_pwm();
        _move_to_center();
    }

    ~PwmServo()
    {
        if (_pin != GPIO_NUM_NC) {
            // 释放 LEDC 通道
            ledc_stop(SERVO_PWM_MODE, _channel, 0);
        }
    }

    void set_angle_impl(int angle) override
    {
        if (_pin == GPIO_NUM_NC) {
            mclog::tagWarn(_tag, "set_angle_impl called but pin is NC");
            return;
        }

        int target_angle = _zero_pos + angle;
        // target_angle = uitk::clamp(target_angle, 0, 180);

        // mclog::tagInfo(_tag, "set_angle_impl: pin: {} input_angle: {} zero_pos: {} target_angle: {}",
        //                (int)_pin, angle, _zero_pos, target_angle);

        _write_pwm(target_angle);
        _last_move_time = GetHAL().millis();
    }

    int getCurrentAngle() override
    {
        if (_pin == GPIO_NUM_NC) {
            return 0;
        }

        // PWM 舵机无法读取实际角度，返回当前目标角度
        return _current_angle - _zero_pos;
    }

    bool isMoving() override
    {
        if (_pin == GPIO_NUM_NC) {
            return false;
        }

        // PWM 舵机无法检测实际运动状态，通过时间估算
        uint32_t now = GetHAL().millis();
        uint32_t elapsed = now - _last_move_time;

        // 根据角度移动量估算时间
        int angle_diff = abs(_current_angle - _prev_target_angle);

        // 动态计算每度所需时间，考虑角度差越大速度越快
        // 小角度移动（<5度）：每度约15ms
        // 中等角度移动（5-30度）：每度约10ms
        // 大角度移动（>30度）：每度约8ms
        uint32_t ms_per_degree;
        if (angle_diff < 5) {
            ms_per_degree = 15;
        } else if (angle_diff < 30) {
            ms_per_degree = 10;
        } else {
            ms_per_degree = 8;
        }

        uint32_t estimated_time = angle_diff * ms_per_degree;

        // 添加基础缓冲时间（50ms）和角度相关缓冲（每度1ms）
        uint32_t buffer_time = 50 + angle_diff;

        // 判断是否仍在运动中
        return elapsed < (estimated_time + buffer_time);
    }

    void setTorqueEnabled(bool enabled) override
    {
        Servo::setTorqueEnabled(enabled);
        _torque_enabled = enabled;

        if (_pin != GPIO_NUM_NC) {
            if (!enabled) {
                // 释放扭矩：停止发送 PWM 信号
                ledc_stop(SERVO_PWM_MODE, _channel, 0);
            } else {
                // 重新使能：恢复当前位置
                _write_pwm(_current_angle);
            }
        }
    }

    bool getTorqueEnabled() override
    {
        return _torque_enabled;
    }

    void setCurrentAngleAsZero() override
    {
        if (_pin == GPIO_NUM_NC) {
            return;
        }

        _zero_pos = _current_angle;  // 将当前位置设为零点

        Settings settings(_setting_ns, true);
        settings.SetInt(_zero_pos_key, _zero_pos);

        mclog::tagInfo(_tag, "pin: {} set zero pos: {} to settings",
                       (int)_pin, _zero_pos);
    }

    void rotate(int velocity) override
    {
        if (_pin == GPIO_NUM_NC) {
            return;
        }

        // PWM 舵机不支持连续旋转模式，但可以模拟
        velocity = uitk::clamp(velocity, -1000, 1000);

        if (velocity == 0) {
            // 停止在当前位置
            _write_pwm(_current_angle);
        } else {
            // 将速度映射到角度偏移，模拟旋转效果
            // 速度范围 -1000 到 1000，映射到 -45 到 +45 度
            int angle_offset = velocity / 22;  // 1000/22 ≈ 45
            int target = uitk::clamp(90 + angle_offset, 0, 180);
            _write_pwm(target);
            _last_move_time = GetHAL().millis();
        }
    }

private:
    gpio_num_t _pin;
    int _zero_pos = 90;
    int _current_angle = 90;
    int _prev_target_angle = 90;
    std::string _setting_ns;
    std::string _zero_pos_key;
    ledc_channel_t _channel;
    bool _torque_enabled = true;
    uint32_t _last_move_time = 0;

    void _init_pwm()
    {
        if (_pin == GPIO_NUM_NC) {
            return;
        }

        // 配置 LEDC 定时器
        ledc_timer_config_t timer_conf = {
            .speed_mode = SERVO_PWM_MODE,
            .duty_resolution = (ledc_timer_bit_t)SERVO_PWM_RESOLUTION,
            .timer_num = SERVO_PWM_TIMER,
            .freq_hz = SERVO_PWM_FREQ_HZ,
            .clk_cfg = LEDC_AUTO_CLK
        };
        ESP_ERROR_CHECK(ledc_timer_config(&timer_conf));

        // 静态分配 LEDC 通道
        static int next_channel_num = 0;
        _channel = (ledc_channel_t)next_channel_num;
        next_channel_num++;

        if (_channel > LEDC_CHANNEL_7) {
            mclog::tagError(_tag, "No more LEDC channels available!");
            return;
        }

        // 配置 LEDC 通道
        ledc_channel_config_t channel_conf = {
            .gpio_num = _pin,
            .speed_mode = SERVO_PWM_MODE,
            .channel = _channel,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = SERVO_PWM_TIMER,
            .duty = 0,
            .hpoint = 0
        };
        ESP_ERROR_CHECK(ledc_channel_config(&channel_conf));

        mclog::tagInfo(_tag, "PWM initialized on pin {} with channel {}", (int)_pin, (int)_channel);
    }

    void _move_to_center()
    {
        if (_pin == GPIO_NUM_NC) {
            mclog::tagInfo(_tag, "pin: NC - skipping move_to_center");
            return;
        }

        mclog::tagInfo(_tag, "pin: {} moving to center (90°)", (int)_pin);

        // 移动到中心位置
        _write_pwm(90);
        vTaskDelay(pdMS_TO_TICKS(500));  // 等待舵机移动到位

        mclog::tagInfo(_tag, "pin: {} move to center completed", (int)_pin);
    }

    void _write_pwm(int angle)
    {
        if (_pin == GPIO_NUM_NC) {
            mclog::tagWarn(_tag, "pin: NC - skipping PWM write");
            return;
        }

        if (!_torque_enabled) {
            mclog::tagDebug(_tag, "pin: {} torque disabled - skipping PWM write", (int)_pin);
            return;
        }
        angle=((_zero_pos-angle)/10)+_zero_pos;//映射到0-180度
        

        if((int)_pin == 6)
        {
            mclog::tagInfo(_tag, "<>    angle: {}° ", angle-_zero_pos);
            int min_angle = _zero_pos - 50;
            int max_angle = _zero_pos + 50;
            angle = uitk::clamp(angle, min_angle, max_angle);
            
        }
        if((int)_pin == 7)
        {
            mclog::tagInfo(_tag, "||    angle: {}° ", angle-_zero_pos);

            int min_angle = _zero_pos - 20;
            int max_angle = _zero_pos + 40;
            angle = uitk::clamp(angle, min_angle, max_angle);
            
        }


        mclog::tagInfo(_tag, "xianzhi        zero: {}      angle: {}° ", _zero_pos, angle-_zero_pos);

        _prev_target_angle = _current_angle;
        _current_angle = angle;

        // 计算脉宽（微秒）
        // 0度 -> 500us, 180度 -> 2500us
        float pulse_us = SERVO_PULSE_MIN_US + (angle * (SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US) / 180.0f);

        // 转换为占空比（0-1023，10-bit）
        // 占空比 = (脉宽 / 周期) * 2^10
        uint32_t duty = (uint32_t)(pulse_us * 1023.0f / SERVO_PERIOD_US);

        // 限制占空比范围
        if (duty > 1023) {
            duty = 1023;
        }

        // 设置占空比
        ESP_ERROR_CHECK(ledc_set_duty(SERVO_PWM_MODE, _channel, duty));
        ESP_ERROR_CHECK(ledc_update_duty(SERVO_PWM_MODE, _channel));

        // mclog::tagInfo(_tag, "pin: {} angle: {}° pulse: {}us duty: {} (zero_pos: {}°, range: {}°-{}°)", 
        //               (int)_pin, angle, (int)pulse_us, duty, _zero_pos, min_angle, max_angle);
    }
};

void Hal::servo_init()
{
    mclog::tagInfo("HAL-Servo", "init - PWM mode");

    auto motion = std::make_unique<Motion>(
        std::make_unique<PwmServo>(GPIO_NUM_6, Vector2i(-1280, 1280), "servo", "zero_pos_1"),
        std::make_unique<PwmServo>(GPIO_NUM_7, Vector2i(0, 900), "servo", "zero_pos_2")
    );

    motion->init();

    GetStackChan().attachMotion(std::move(motion));

    mclog::tagInfo("HAL-Servo", "PWM servos initialized - Yaw: GPIO 6, Pitch: GPIO 7");
}
