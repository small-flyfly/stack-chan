/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"
#include <mooncake_log.h>
#include <mcp_server.h>
#include <stackchan/stackchan.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

using namespace stackchan;

static const std::string _tag = "HAL-MCP";

// 动作库函数实现
namespace MotionLibrary {

// 点头动作 - 表示同意或认可
void performNod(int speed = 300) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(speed);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 点头动作序列：向上 -> 向下 -> 回到原位
    motion.pitchServo().moveWithSpeed(-300, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.pitchServo().moveWithSpeed(100, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.pitchServo().moveWithSpeed(0, speed);
}

// 摇头动作 - 表示不同意或否定
void performShake(int speed = 300) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(speed);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 摇头动作序列：向左 -> 向右 -> 回到原位
    motion.yawServo().moveWithSpeed(-400, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.yawServo().moveWithSpeed(400, speed);
    vTaskDelay(pdMS_TO_TICKS(500));
    motion.yawServo().moveWithSpeed(0, speed);
}

// 跳舞动作 - 表示开心或庆祝
void performDance(int speed = 250) {
    auto& motion = GetStackChan().motion();

    // 先回到原点
    motion.goHome(speed);
    vTaskDelay(pdMS_TO_TICKS(500));

    // 跳舞动作序列：左右摆动 + 上下点头
    for (int i = 0; i < 3; i++) {
        // 左右摆动
        motion.yawServo().moveWithSpeed(-200, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        motion.yawServo().moveWithSpeed(200, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        motion.yawServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(300));

        // 上下点头
        motion.pitchServo().moveWithSpeed(-150, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        motion.pitchServo().moveWithSpeed(150, speed);
        vTaskDelay(pdMS_TO_TICKS(300));
        motion.pitchServo().moveWithSpeed(0, speed);
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    // 回到原点
    motion.goHome(speed);
}

} // namespace MotionLibrary

void Hal::xiaozhi_mcp_init()
{
    mclog::tagInfo(_tag, "init");

    // https://github.com/78/xiaozhi-esp32/blob/main/docs/mcp-usage.md
    auto& mcp_server = McpServer::GetInstance();

    // 动作库工具 - 告诉AI可以调用这些动作
    mclog::tagInfo(_tag, "add motion library tools");

    // 点头动作
    mcp_server.AddTool(
        "self.motion.nod",
        "Perform a nodding action (head up and down). Use this to express agreement, acknowledgment, or saying 'yes'. "
        "This action moves the head up and down twice. Speed controls the movement speed (100-300, default 150). "
        "Trigger phrases: '点头', '同意', '是的', '对', '好的', '没问题', '认可', '确认', '肯定', '赞同', '可以'",
        PropertyList({Property("speed", kPropertyTypeInteger, 150, 100, 300)}),
        [](const PropertyList& properties) -> ReturnValue {
            int speed = properties["speed"].value<int>();
            mclog::tagInfo(_tag, "Performing nod action with speed: {}", speed);
            MotionLibrary::performNod(speed);
            return true;
        });

    // 摇头动作
    mcp_server.AddTool(
        "self.motion.shake",
        "Perform a head shaking action (head left and right). Use this to express disagreement, negation, or saying 'no'. "
        "This action moves the head left and right twice. Speed controls the movement speed (100-300, default 150). "
        "Trigger phrases: '摇头', '不同意', '不是', '不对', '不行', '不可以', '否定', '拒绝', '反对', '错误', '不行'",
        PropertyList({Property("speed", kPropertyTypeInteger, 150, 100, 300)}),
        [](const PropertyList& properties) -> ReturnValue {
            int speed = properties["speed"].value<int>();
            mclog::tagInfo(_tag, "Performing shake action with speed: {}", speed);
            MotionLibrary::performShake(speed);
            return true;
        });

    // 跳舞动作
    mcp_server.AddTool(
        "self.motion.dance",
        "Perform a dancing action. Use this to express happiness, celebration, or excitement. "
        "This action combines head shaking and nodding in a rhythmic pattern. Speed controls the movement speed (100-300, default 200). "
        "Trigger phrases: '跳舞', '开心', '庆祝', '高兴', '快乐', '兴奋', '欢乐', '派对', '音乐', '摇摆', '动起来'",
        PropertyList({Property("speed", kPropertyTypeInteger, 200, 100, 300)}),
        [](const PropertyList& properties) -> ReturnValue {
            int speed = properties["speed"].value<int>();
            mclog::tagInfo(_tag, "Performing dance action with speed: {}", speed);
            MotionLibrary::performDance(speed);
            return true;
        });

    // 设置舵机角度工具
    mclog::tagInfo(_tag, "add motion.set_angles tool");
    mcp_server.AddTool(
        "self.motion.set_angles",
        "Set angles of robot's servos (head movement). Yaw controls left/right (-1280 to "
        "1280), Pitch controls up/down (0 to 900). Note: 10 units equals 1 degree. For natural movement, prefer angles "
        "within +/- 300 (30 degrees) unless instructed otherwise. Speed controls the movement speed (100-500).",
        PropertyList({Property("yaw", kPropertyTypeInteger, 0, -1280, 1280),
                      Property("pitch", kPropertyTypeInteger, 0, 0, 900),
                      Property("speed", kPropertyTypeInteger, 150, 100, 500)}),
        [this](const PropertyList& properties) -> ReturnValue {
            int pitch = properties["pitch"].value<int>();
            int yaw   = properties["yaw"].value<int>();
            int speed = properties["speed"].value<int>();

            mclog::tagInfo(_tag, "motion set angles: pitch: {}, yaw: {}, speed: {}", pitch, yaw, speed);

            auto& motion = GetStackChan().motion();
            motion.pitchServo().moveWithSpeed(pitch, speed);
            motion.yawServo().moveWithSpeed(yaw, speed);

            return true;
        });

    // 设置LED颜色工具
    mclog::tagInfo(_tag, "add led.set_color tool");
    mcp_server.AddTool(
        "self.led.set_color",
        "Set the color of the RGB LED strip. Each channel (red, green, blue) ranges from 0 to 255. "
        "Note: For power saving and eye protection, it is recommended to keep each channel value below 126.",
        PropertyList({Property("red", kPropertyTypeInteger, 0, 0, 168),
                      Property("green", kPropertyTypeInteger, 0, 0, 168),
                      Property("blue", kPropertyTypeInteger, 0, 0, 168)}),
        [this](const PropertyList& properties) -> ReturnValue {
            int r = properties["red"].value<int>();
            int g = properties["green"].value<int>();
            int b = properties["blue"].value<int>();

            mclog::tagInfo(_tag, "led set color: r: {}, g: {}, b: {}", r, g, b);
            GetHAL().showRgbColor(r, g, b);
            return true;
        });
}
