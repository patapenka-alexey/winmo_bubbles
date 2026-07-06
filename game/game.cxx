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

    //loading states in the engine (simple state-machine)
    //using this index we can switch the states among themselves
    engine->push_state_and_init(select_mode_state::instance()); //0
    engine->push_state_and_init(classic_state::instance()); //1
    engine->push_state_and_init(extreme_state::instance()); //2
    engine->push_state_and_init(level_complete_state::instance()); //3
    engine->push_state_and_init(game_over_state::instance()); //4
    //set a first current state
    engine->current_state = engine->states[0];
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
