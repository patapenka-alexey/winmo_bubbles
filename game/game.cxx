#include "game.hxx"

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
    settings = std::make_unique<SettingsHandler>("./data/config/settings.ini");

    //loading states in the engine (enum + lazy-init factory)
    select_mode_state::instance()->set_context(context);
    select_mode_state::instance()->set_settings(*settings);
    engine->register_state(grottans::state_id::select_mode, select_mode_state::instance());

    classic_state::instance()->set_context(context);
    classic_state::instance()->set_settings(*settings);
    engine->register_state(grottans::state_id::classic, classic_state::instance());

    extreme_state::instance()->set_context(context);
    extreme_state::instance()->set_settings(*settings);
    engine->register_state(grottans::state_id::extreme, extreme_state::instance());

    level_complete_state::instance()->set_context(context);
    engine->register_state(grottans::state_id::level_complete, level_complete_state::instance());

    game_over_state::instance()->set_context(context);
    game_over_state::instance()->set_settings(*settings);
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
        context.frame_delta = std::chrono::duration_cast<milli_sec>(now - start);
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
