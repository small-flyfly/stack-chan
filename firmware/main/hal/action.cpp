/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"
#include <mooncake_log.h>
#include <stackchan/stackchan.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

using namespace stackchan;

static const std::string _tag = "HAL-Action";

// 动作库函数实现
namespace ActionLibrary {

// 点头动作 - 表示同意或认可
void performNod(int speed) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(speed);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 点头动作序列：向上 -> 向下 -> 回到原位
    motion.pitchServo().moveWithSpeed(300, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.pitchServo().moveWithSpeed(-100, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.pitchServo().moveWithSpeed(0, speed);
}

// 摇头动作 - 表示不同意或否定
void performShake(int speed) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(speed);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 摇头动作序列：向左 -> 向右 -> 回到原位
    motion.yawServo().moveWithSpeed(-400, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.yawServo().moveWithSpeed(400, speed);
    vTaskDelay(pdMS_TO_TICKS(800));
    motion.yawServo().moveWithSpeed(0, speed);
}

// 跳舞动作 - 表示开心或庆祝
void performDance(int speed) {
    auto& motion = GetStackChan().motion();
    speed=400;
    
    // 先回到原点
    motion.goHome(100);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 跳舞动作序列：左右摆动 + 上下点头
    for (int i = 0; i < 2; i++) {
        // 左右摆动
        motion.yawServo().moveWithSpeed(-300, speed);
        vTaskDelay(pdMS_TO_TICKS(400));
        motion.yawServo().moveWithSpeed(300, speed);
        vTaskDelay(pdMS_TO_TICKS(800));
        motion.yawServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(400));

        // 上下点头
        motion.pitchServo().moveWithSpeed(-250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        motion.pitchServo().moveWithSpeed(250, speed);
        vTaskDelay(pdMS_TO_TICKS(600));
        motion.pitchServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    // 回到原点
    motion.goHome(100);
}

// 跳舞动作2 - 画8字动作
void performDance2(int speed) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(100);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 画8字动作：横轴和纵轴同时运动
    for (int i = 0; i < 3; i++) {
        // 左上
        motion.yawServo().moveWithSpeed(-300, speed);
        motion.pitchServo().moveWithSpeed(200, speed);
        vTaskDelay(pdMS_TO_TICKS(400));
        
        // 右上
        motion.yawServo().moveWithSpeed(300, speed);
        motion.pitchServo().moveWithSpeed(200, speed);
        vTaskDelay(pdMS_TO_TICKS(400));
        
        // 右下
        motion.yawServo().moveWithSpeed(300, speed);
        motion.pitchServo().moveWithSpeed(-200, speed);
        vTaskDelay(pdMS_TO_TICKS(400));
        
        // 左下
        motion.yawServo().moveWithSpeed(-300, speed);
        motion.pitchServo().moveWithSpeed(-200, speed);
        vTaskDelay(pdMS_TO_TICKS(400));
    }

    // 回到原点
    motion.goHome(100);
}

// 跳舞动作3 - 圆周摇摆动作
void performDance3(int speed) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(100);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 圆周摇摆动作：横轴和纵轴同时运动
    for (int i = 0; i < 3; i++) {
        // 上
        motion.yawServo().moveWithSpeed(0, speed);
        motion.pitchServo().moveWithSpeed(250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 右上
        motion.yawServo().moveWithSpeed(300, speed);
        motion.pitchServo().moveWithSpeed(250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 右
        motion.yawServo().moveWithSpeed(300, speed);
        motion.pitchServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 右下
        motion.yawServo().moveWithSpeed(300, speed);
        motion.pitchServo().moveWithSpeed(-250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 下
        motion.yawServo().moveWithSpeed(0, speed);
        motion.pitchServo().moveWithSpeed(-250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 左下
        motion.yawServo().moveWithSpeed(-300, speed);
        motion.pitchServo().moveWithSpeed(-250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 左
        motion.yawServo().moveWithSpeed(-300, speed);
        motion.pitchServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        
        // 左上
        motion.yawServo().moveWithSpeed(-300, speed);
        motion.pitchServo().moveWithSpeed(250, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    // 回到原点
    motion.goHome(100);
}

} // namespace ActionLibrary
