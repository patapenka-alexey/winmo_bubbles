#pragma once

#include <chrono>
#include <cstddef>

#include "config.hxx"

struct GameContext {
    MODE mode = MODE::classic;
    bool sound = true;
    bool load_saved_state = false;
    size_t level = 1;
    size_t score = 0;
    size_t score_max_classic = 0;
    size_t score_max_extreme = 0;
    size_t score_in_the_end_of_level = 0;
    std::chrono::milliseconds frame_delta;
};
