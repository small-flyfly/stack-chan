/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo.h"
#include <hal/hal.h>

using namespace uitk;

namespace stackchan::motion {

static SpringOptions_t _default_spring_options = {
    .stiffness = 120.0,  // 降低刚度，使动作更柔和
    .damping   = 18.0,   // 降低阻尼，增加一点弹性

    .mass     = 1.2,      // 增加质量，使动作更有分量感
    .velocity = 0.0,

    .restSpeed = 0.05,   // 降低静止速度阈值，更精确控制
    .restDelta = 0.05,   // 降低静止位置阈值，更精确控制

    .duration       = 0.0,
    .bounce         = 0.0,
    .visualDuration = 0.0,
};

void Servo::init()
{
    apply_default_spring_options();

    _angle_anim.teleport(getCurrentAngle());
    update();

    setTorqueEnabled(false);
}

void Servo::update()
{
    // Update at 50Hz
    if (GetHAL().millis() - _last_tick < 20) {
        return;
    }
    _last_tick = GetHAL().millis();

    // Apply animation
    if (!_angle_anim.done()) {
        _angle_anim.update();
        set_angle_impl(static_cast<int>(_angle_anim.directValue()));
    }

    // Snap to target angle when animation ends
    else if (_snap_to_target_on_rest) {
        _snap_to_target_on_rest = false;
        set_angle_impl(_angle_anim.end);
    }

    // Auto release torque on rest
    else if (_auto_torque_release_enabled && !isMoving()) {
        if (GetHAL().millis() - _last_torque_check_tick > 200) {
            if (getTorqueEnabled()) {
                setTorqueEnabled(false);
            }
            _last_torque_check_tick = GetHAL().millis();
        }
    }
}

void Servo::move(int angle)
{
    apply_default_spring_options();
    setTorqueEnabled(true);  // 自动使能扭矩
    update_angle_anim_target(angle);
}

void Servo::moveWithSpringParams(int angle, float stiffness, float damping)
{
    _angle_anim.springOptions().visualDuration = 0.0f;  // Disable timing override
    _angle_anim.springOptions().stiffness      = stiffness;
    _angle_anim.springOptions().damping        = damping;
    setTorqueEnabled(true);  // 自动使能扭矩

    update_angle_anim_target(angle);
}

void Servo::moveWithSpeed(int angle, int speed)
{
    auto spring_options = map_speed_to_spring_options(speed);
    moveWithSpringParams(angle, spring_options.stiffness, spring_options.damping);
}

int Servo::getCurrentAngle()
{
    return _angle_anim.directValue();
}

void Servo::apply_default_spring_options()
{
    auto& options          = _angle_anim.springOptions();
    options.visualDuration = 0.0f;  // Disable timing override
    options.stiffness      = _default_spring_options.stiffness;
    options.damping        = _default_spring_options.damping;
}

void Servo::update_angle_anim_target(int angle)
{
    if (_auto_angle_sync_enabled) {
        _angle_anim.teleport(getCurrentAngle());  // Use current angle as start
    }
    _angle_anim             = angle;  // Apply new target
    _snap_to_target_on_rest = true;
}

uitk::SpringOptions_t Servo::map_speed_to_spring_options(int speed)
{
    speed = uitk::clamp(speed, 0, 1000);

    // 1. 计算 Stiffness (刚度)
    // 使用三次方映射使低速时更柔和，高速时更有力
    // 当 speed=0 时，k = 80
    // 当 speed=500 时，k = 80 + 0.125 * 320 = 120
    // 当 speed=1000 时，k = 80 + 320 = 400
    float k_min           = 80.0f;
    float k_max           = 400.0f;
    float normalizedSpeed = speed / 1000.0f;
    // 使用三次方映射，使低速时更平滑
    float stiffness = k_min + powf(normalizedSpeed, 3.0f) * (k_max - k_min);

    // 2. 计算 Damping (阻尼)
    // 使用略低于临界阻尼的值，增加一点点弹性感
    // 临界阻尼系数从 2.0 降到 1.8，使动作更自然
    float mass    = 1.2f;  // 与默认质量一致
    float damping = 1.8f * sqrtf(mass * stiffness);

    // 3. 构造选项
    uitk::SpringOptions_t options = _default_spring_options;
    options.stiffness             = stiffness;
    options.damping               = damping;
    options.mass                  = mass;

    // 4. 动态调整静止阈值
    // 根据速度平滑调整阈值，使动作更精确
    float threshold_factor = 0.05f + (normalizedSpeed * 0.15f);
    options.restDelta = threshold_factor;
    options.restSpeed = threshold_factor;

    return options;
}

}  // namespace stackchan::motion
