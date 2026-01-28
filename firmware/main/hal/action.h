/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// 动作库函数
namespace ActionLibrary {

// 点头动作 - 表示同意或认可
void performNod(int speed = 300);

// 摇头动作 - 表示不同意或否定
void performShake(int speed = 300);

// 跳舞动作 - 表示开心或庆祝
void performDance(int speed = 350);

} // namespace ActionLibrary
