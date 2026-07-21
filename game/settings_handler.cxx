#include "settings_handler.hxx"

static std::string end_of_the_line_crossplatform(const std::string& input)
{
#ifdef __unix__
    return input;
#endif
#ifdef _WIN32
    return input + "\r";
#endif
}

SettingsHandler::SettingsHandler(const std::string& filename)
    : ini{ filename }
{
}

void SettingsHandler::read_into(const std::string& section, GameContext& ctx)
{
    unsigned long long temp = ini.get_int(section, "g_MODE");
    if (temp == 0)
        ctx.mode = MODE::non;
    else if (temp == 1)
        ctx.mode = MODE::classic;
    else if (temp == 2)
        ctx.mode = MODE::extreme;

    ctx.level = static_cast<size_t>(ini.get_int(section, "g_LEVEL"));
    ctx.score = static_cast<size_t>(ini.get_int(section, "g_SCORE"));
    ctx.score_max_classic = static_cast<size_t>(ini.get_int(section, "g_SCORE_MAX_CLASSIC"));
    ctx.score_max_extreme = static_cast<size_t>(ini.get_int(section, "g_SCORE_MAX_EXTREME"));
    ctx.score_in_the_end_of_level = static_cast<size_t>(ini.get_int(section, "g_score_in_the_end_of_level"));
    ctx.sound = ini.get_boolean(section, "g_SOUND");
}

void SettingsHandler::write_from(const std::string& section, const GameContext& ctx)
{
    if (ctx.mode == MODE::classic)
        ini.set(section, "g_MODE", end_of_the_line_crossplatform("1"));
    else if (ctx.mode == MODE::extreme)
        ini.set(section, "g_MODE", end_of_the_line_crossplatform("2"));
    else
        ini.set(section, "g_MODE", end_of_the_line_crossplatform("0"));

    ini.set(section, "g_LEVEL", end_of_the_line_crossplatform(std::to_string(ctx.level)));
    ini.set(section, "g_SCORE", end_of_the_line_crossplatform(std::to_string(ctx.score)));
    ini.set(section, "g_SCORE_MAX_CLASSIC", end_of_the_line_crossplatform(std::to_string(ctx.score_max_classic)));
    ini.set(section, "g_SCORE_MAX_EXTREME", end_of_the_line_crossplatform(std::to_string(ctx.score_max_extreme)));
    ini.set(section, "g_score_in_the_end_of_level", end_of_the_line_crossplatform(std::to_string(ctx.score_in_the_end_of_level)));

    if (ctx.sound)
        ini.set(section, "g_SOUND", end_of_the_line_crossplatform("true"));
    else
        ini.set(section, "g_SOUND", end_of_the_line_crossplatform("false"));
}

GameContext SettingsHandler::load_saved()
{
    GameContext ctx;
    read_into("Saved", ctx);
    return ctx;
}

void SettingsHandler::save_saved(const GameContext& ctx)
{
    write_from("Saved", ctx);
}

void SettingsHandler::flush()
{
    ini.save_settings_to_file();
}
