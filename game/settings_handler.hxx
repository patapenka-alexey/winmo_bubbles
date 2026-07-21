#pragma once

#include <memory>
#include <string>

#include "game_context.hxx"
#include "ini_handler.hxx"

class SettingsHandler {
public:
    explicit SettingsHandler(const std::string& filename);

    GameContext load_saved();
    void save_saved(const GameContext& ctx);
    void flush();

private:
    grottans::ini_handler ini;
    void read_into(const std::string& section, GameContext& ctx);
    void write_from(const std::string& section, const GameContext& ctx);
};
