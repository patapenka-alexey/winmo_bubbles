#pragma once

#include <chrono>
#include <cstddef>

using milli_sec = std::chrono::milliseconds;

enum class MODE {
    non,
    classic,
    extreme
};

namespace GameConfig {
    inline constexpr float OFFSET = 1.f;
    inline constexpr float OFFSET_IN_SCREEN_COORD = 0.1818f;
    inline constexpr size_t FIELD_WIDTH = 10;
    inline constexpr size_t FIELD_HEIGHT = 10;
    inline constexpr size_t FRAME_OF_DISAPPEARING = 16;
    inline constexpr size_t FRAME_OF_FALLING = 8;
    inline constexpr size_t FRAME_OF_SHIFTING = 8;
    inline constexpr size_t FRAME_OF_FLIPING = 6;
    inline constexpr float FPS = 60.f;
    inline constexpr float FPS_FALLING = 140.f;
    inline constexpr float FPS_SHIFTING = 120.f;
    inline constexpr float FPS_FLIPING = 60.f;
}
