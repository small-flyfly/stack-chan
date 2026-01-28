/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "animation.h"
#include "../stackchan.h"
#include <hal/hal.h>

using namespace stackchan::animation;

void Keyframe::apply()
{
    auto& stackchan = GetStackChan();
    auto& avatar    = stackchan.avatar();
    auto& motion    = stackchan.motion();

    auto apply_feature = [&](const FeatureKeyframe& kf, avatar::Feature& feat) {
        feat.setPosition(kf.position);
        feat.setRotation(kf.rotation);
        feat.setWeight(kf.weight);
    };
    apply_feature(leftEye, avatar.leftEye());
    apply_feature(rightEye, avatar.rightEye());
    apply_feature(mouth, avatar.mouth());

    auto apply_servo = [&](const ServoKeyframe& kf, motion::Servo& servo) { servo.moveWithSpeed(kf.angle, kf.speed); };
    apply_servo(yawServo, motion.yawServo());
    apply_servo(pitchServo, motion.pitchServo());
}

void Timeline::start()
{
    if (_keyframe_sequence.empty()) {
        _status = Status::Finished;
        return;
    }
    _current_index = 0;
    _status        = Status::Playing;
    _start_time    = GetHAL().millis();
    _apply_current_keyframe();
}

void Timeline::stop()
{
    _status        = Status::Idle;
    _current_index = 0;
}

void Timeline::pause()
{
    if (_status == Status::Playing) {
        _status       = Status::Paused;
        _elapsed_time = GetHAL().millis() - _start_time;
    }
}

void Timeline::resume()
{
    if (_status == Status::Paused) {
        _status     = Status::Playing;
        _start_time = GetHAL().millis() - _elapsed_time;
    }
}

void Timeline::update()
{
    if (_status != Status::Playing) {
        return;
    }

    if (_keyframe_sequence.empty()) {
        _status = Status::Finished;
        return;
    }

    uint32_t now = GetHAL().millis();
    uint32_t elapsed = now - _start_time;

    // 添加过渡期：在关键帧切换前添加100ms的平滑过渡
    uint32_t transition_time = 100;
    uint32_t duration_with_transition = _keyframe_sequence[_current_index].durationMs;

    if (elapsed >= duration_with_transition) {
        _current_index++;
        if (_current_index >= _keyframe_sequence.size()) {
            if (_loop) {
                _current_index = 0;
            } else {
                _status = Status::Finished;
                return;
            }
        }
        _start_time = now;
        _apply_current_keyframe();
    } else if (elapsed >= duration_with_transition - transition_time) {
        // 在过渡期进行插值，使动作更平滑
        float progress = (float)(elapsed - (duration_with_transition - transition_time)) / transition_time;
        _interpolate_keyframes(progress);
    }
}

void Timeline::_interpolate_keyframes(float progress)
{
    if (_current_index + 1 >= _keyframe_sequence.size()) {
        return;
    }

    auto& current = _keyframe_sequence[_current_index];
    auto& next = _keyframe_sequence[_current_index + 1];

    // 使用缓动函数使过渡更自然
    float eased_progress = _easeInOutCubic(progress);

    auto& stackchan = GetStackChan();
    auto& motion = stackchan.motion();

    // 对舵机角度进行插值
    int interpolated_yaw = current.yawServo.angle + (next.yawServo.angle - current.yawServo.angle) * eased_progress;
    int interpolated_pitch = current.pitchServo.angle + (next.pitchServo.angle - current.pitchServo.angle) * eased_progress;

    // 使用当前关键帧和下一个关键帧的平均速度
    int avg_speed = (current.yawServo.speed + next.yawServo.speed) / 2;

    motion.moveWithSpeed(interpolated_yaw, interpolated_pitch, avg_speed);
}

float Timeline::_easeInOutCubic(float x)
{
    return x < 0.5f ? 4 * x * x * x : 1 - powf(-2 * x + 2, 3) / 2;
}

void Timeline::_apply_current_keyframe()
{
    if (_current_index < _keyframe_sequence.size()) {
        _keyframe_sequence[_current_index].apply();
    }
}
