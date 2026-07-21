#include <cmath>
#include <fstream>

#include "classic_state.hxx"
#include "game_over_state.hxx"
#include "level_complete_state.hxx"
#include "select_mode_state.hxx"

classic_state classic_state::m_classic_state;

classic_state::~classic_state()
{

    delete sound_fall;
    delete sound_destroy_big_form;
}

bool classic_state::init(grottans::engine* e)
{
    engine = e;

    ///field
    game_field = std::make_unique<field>(engine);
    game_field->set_context(*context);
    game_field->init();
    game_field->fill_clasic();

    ///progress desk
    progress = std::make_unique<progress_desk>(engine);
    progress->set_context(*context);
    progress->init();
    progress->set_line_in_null();

    ///sounds
    sound_fall = engine->create_sound_buffer("./data/sounds/00_falling");
    sound_destroy_big_form = engine->create_sound_buffer("./data/sounds/02_destroy_big_form");

    return EXIT_SUCCESS;
}

void classic_state::cleanup() {}

void classic_state::pause() {}

void classic_state::resume()
{
    game_field->undisappearing_all();
    game_field->unfalling_unshifting_all();
    game_field->visible_all();
    game_field->selector->position.x = 5;
    game_field->selector->position.y = 5;
    progress->set_line_in_null();
    progress->set_displayed_points(0);
    progress->set_level_complete_flag(false);
    
    if (context->load_saved_state){
        GameContext loaded = settings->load_saved();
        context->score = loaded.score;
        context->level = loaded.level;
        context->score_in_the_end_of_level = loaded.score_in_the_end_of_level;
        context->mode = loaded.mode;
        if (context->score != 0){
            game_field->load_field_from_file();
        }
        progress->update_progress_line_after_restore();
        context->load_saved_state = false;
    } else {
        game_field->fill_clasic();
    }

    progress->set_displayed_score(context->score);
}

void classic_state::handle_events()
{
    grottans::event e;

    engine->input(/*out*/ e);

    if (game_field->f_state != field::field_state::fixed)
        return;

    if (e == grottans::event::mouse_right_released) {
        if (update_selector_position(grottans::event::mouse_right_released)) {
            e = grottans::event::start_pressed;
        }
    }

    if (e == grottans::event::mouse_left_pressed) {
        if (update_selector_position(grottans::event::mouse_left_pressed)) {
            e = grottans::event::start_released;
        }
    }

    switch (e) {
    case grottans::event::turn_off: {
        engine->loop = false;
        break;
    }
    case grottans::event::escape_released: {
        settings->save_saved(*context);
        settings->flush();
        game_field->save_field_to_file();
        context->level = 1;
        context->score = 0;
        context->score_in_the_end_of_level = 0;
        engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::select_mode));
        break;
    }
    case grottans::event::start_pressed: {
        handle_start_pressed_event();
        break;
    }
    case grottans::event::start_released: {
        handle_start_released_event();
        break;
    }
    case grottans::event::left_released: {
        handle_left_released_event();
        break;
    }
    case grottans::event::right_released: {
        handle_right_released_event();
        break;
    }
    case grottans::event::up_released: {
        handle_up_released_event();
        break;
    }
    case grottans::event::down_released: {
        handle_down_released_event();
        break;
    }
    default:
        break;
    }
}

void classic_state::update()
{
    game_field->update_blocks_coord();

    if (game_field->is_all_fixed()) {

        game_field->mark_falling_blocks();

        if (!game_field->are_there_falling_blocks()) {

            game_field->if_right_row_free_add_right_row();
            game_field->mark_shifting_blocks();

            if (game_field->is_all_fixed()) {

                if (game_field->is_game_over_classic()) {
                    engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::game_over));
                }
                if (progress->get_level_complete_flag()) {
                    context->level++;
                    engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::level_complete));
                }
            }
        }
    }
}

void classic_state::draw()
{
    game_field->draw();
    progress->draw();

    engine->swap_buffers();
}

bool classic_state::update_selector_position(grottans::event event)
{
    double i = 0;
    double j = 0;

    if (game_field->is_mouse_clicked_in_field(event, i, j)) {

        game_field->selector->position.x = static_cast<float>(j);
        game_field->selector->position.y = static_cast<float>(i);
    } else {
        return false;
    }
    return true;
}

void classic_state::handle_start_pressed_event()
{
    size_t combo = game_field->get_current_combo_blocks_number();
    size_t points = progress->blocks_to_points(combo);
    progress->set_combo_points(points);
}

void classic_state::handle_start_released_event()
{
    size_t i = static_cast<size_t>(game_field->selector->position.y);
    size_t j = static_cast<size_t>(game_field->selector->position.x);

    bool search = game_field->can_select(i, j);

    if (search && game_field->gems[i][j]->visible == true && game_field->gems[i][j]->color != palette::non) {
        game_field->gems[i][j]->selected = true;

        size_t selected_blocks = game_field->selecting_to_disappearing();

        if (selected_blocks) {
            game_field->f_state = field::field_state::disappearing;
        }

        if (selected_blocks > 1 && context->sound) {
            sound_fall->play(grottans::sound_buffer::properties::once);
        }
        if (selected_blocks > 9 && context->sound) {
            sound_destroy_big_form->play(grottans::sound_buffer::properties::once);
        }

        size_t points = progress->blocks_to_points(selected_blocks);
        context->score += points;
        progress->increase_progress(points, context->level);
        progress->set_displayed_points(points);

        game_field->unselect_all();
    }
    progress->set_displayed_score(context->score);
}

void classic_state::handle_left_released_event()
{
    if (game_field->selector->position.x > 0) {
        game_field->selector->position.x -= GameConfig::OFFSET;
    } else {
        game_field->selector->position.x = 9.f;
    }

    size_t combo = game_field->get_current_combo_blocks_number();
    size_t points = progress->blocks_to_points(combo);
    progress->set_combo_points(points);
}

void classic_state::handle_right_released_event()
{
    if (game_field->selector->position.x < 9) {
        game_field->selector->position.x += GameConfig::OFFSET;
    } else {
        game_field->selector->position.x = 0.f;
    }

    size_t combo = game_field->get_current_combo_blocks_number();
    size_t points = progress->blocks_to_points(combo);
    progress->set_combo_points(points);
}

void classic_state::handle_up_released_event()
{
    if (game_field->selector->position.y > 0) {
        game_field->selector->position.y -= GameConfig::OFFSET;
    } else {
        game_field->selector->position.y = 9.f;
    }

    size_t combo = game_field->get_current_combo_blocks_number();
    size_t points = progress->blocks_to_points(combo);
    progress->set_combo_points(points);
}

void classic_state::handle_down_released_event()
{
    if (game_field->selector->position.y < 9) {
        game_field->selector->position.y += GameConfig::OFFSET;
    } else {
        game_field->selector->position.y = 0.f;
    }

    size_t combo = game_field->get_current_combo_blocks_number();
    size_t points = progress->blocks_to_points(combo);
    progress->set_combo_points(points);
}
