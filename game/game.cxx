#include "game.hxx"

#include "global_variables.hxx"
#include "states/classic_state.hxx"
#include "states/extreme_state.hxx"
#include "states/game_over_state.hxx"
#include "states/level_complete_state.hxx"
#include "states/select_mode_state.hxx"

game::game(){
    engine = grottans::create_engine();

    //engine->set_window_size(480, 536);

    engine->initialize();

    engine->disable_mouse_moution_event();

    //load settings.ini
    ini_handl = std::make_unique<grottans::ini_handler>("./data/config/settings.ini");
    if (ini_handl->error_check()){
        throw std::runtime_error("ini parser can't parse file");
    }
    ini_handl->load_settings_from_section("Original");

    //loading states in the engine (enum + lazy-init factory)
    engine->register_state(grottans::state_id::select_mode, select_mode_state::instance());
    engine->register_state(grottans::state_id::classic, classic_state::instance());
    engine->register_state(grottans::state_id::extreme, extreme_state::instance());
    engine->register_state(grottans::state_id::level_complete, level_complete_state::instance());
    engine->register_state(grottans::state_id::game_over, game_over_state::instance());
    //set a first current state (lazy-inits on first get_state call)
    engine->current_state = engine->get_state(grottans::state_id::select_mode);
}

game::~game(){
    engine->uninitialize();
    grottans::destroy_engine(engine);
}

void game::run(){
    //main loop
    start = timer.now();
    while (engine->loop) {
        time_point now = timer.now();
        g_frame_delta = std::chrono::duration_cast<milli_sec>(now - start);
        start = now;

        engine->current_state->handle_events();
        engine->current_state->update();
        engine->current_state->draw();

        now = timer.now();
        milli_sec elapsed = std::chrono::duration_cast<milli_sec>(now - start);
        if (elapsed.count() < FRAME_TIME) { //~60fps
            std::this_thread::sleep_for(milli_sec(FRAME_TIME - elapsed.count()));
        }
    }
}
