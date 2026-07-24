#include <cmath>
#include <fstream>

#include "extreme_state.hxx"
#include "game_over_state.hxx"
#include "select_mode_state.hxx"

extreme_state extreme_state::m_extreme_state;

extreme_state::~extreme_state()
{
    delete sound_fall;
    delete sound_destroy_big_form;
    delete sound_flip;
    delete sound_cant_flip;
}

bool extreme_state::init(grottans::engine* e)
{
    engine = e;

    ///field
    game_field = std::make_unique<field>(engine);
    game_field->set_context(*context);
    game_field->init();
    game_field->fill_extreme();

    ///progress desk
    progress = std::make_unique<progress_desk>(engine);
    progress->set_context(*context);
    progress->init();
    progress->set_line_in_null();

    ///sounds
    sound_fall = engine->create_sound_buffer("./data/sounds/00_falling");
    sound_destroy_big_form = engine->create_sound_buffer("./data/sounds/02_destroy_big_form");
    sound_flip = engine->create_sound_buffer("./data/sounds/08_flip");
    sound_cant_flip = engine->create_sound_buffer("./data/sounds/09_cant_flip");

    return EXIT_SUCCESS;
}

void extreme_state::cleanup() {}

void extreme_state::pause() {}

void extreme_state::resume()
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
        game_field->fill_extreme();
    }

    progress->set_displayed_score(context->score);
}

void extreme_state::handle_events()
{
    grottans::event e;

    engine->input(/*out*/ e);

    if (game_field->f_state != field::field_state::fixed)
        return;

    handle_mouse_pressed_event(e);
    handle_mouse_released_event(e);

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
    case grottans::event::start_released: {
        size_t i = static_cast<size_t>(game_field->selector->position.y);
        size_t j = static_cast<size_t>(game_field->selector->position.x);

        if (game_field->gems[i][j]->color == palette::black) {
            break;
        }

        handle_start_released_event(i, j);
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

void extreme_state::update()
{
    game_field->flip_gems_after_animation();
    game_field->update_blocks_coord();

    if (game_field->is_all_fixed()) {
        game_field->add_blocks_at_the_top_of_field();
        game_field->mark_falling_blocks();
        if (!game_field->are_there_falling_blocks()) {

            if (game_field->is_game_over_extreme()) {
                engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::game_over));
            }

            if (progress->get_level_complete_flag()) {
                context->level++;
                engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::level_complete));
            }
        }
    }
}

void extreme_state::draw()
{
    game_field->draw();
    progress->draw();

    engine->swap_buffers();
}

bool extreme_state::handle_mouse_pressed_event(grottans::event& e)
{
    bool result = true;

    if (e == grottans::event::mouse_left_pressed) {

        double i = 0;
        double j = 0;

        if (game_field->is_mouse_clicked_in_field(e, i, j)) {

            game_field->selector->position.x = static_cast<float>(j);
            game_field->selector->position.y = static_cast<float>(i);
            e = grottans::event::start_released;

            size_t combo = game_field->get_current_combo_blocks_number();
            size_t points = progress->blocks_to_points(combo);
            progress->set_combo_points(points);
        } else {
            result = false;
        }
    }

    return result;
}

bool extreme_state::handle_mouse_released_event(grottans::event& e)
{
    if (e == grottans::event::mouse_left_released) {
        double i = 0;
        double j = 0;
        if (game_field->is_mouse_clicked_in_field(e, i, j)) {

            size_t w = engine->get_window_width();
            size_t h = engine->get_window_height();

            size_t mouse_x_pressed = engine->mouse_coord_pressed.x;
            size_t mouse_y_pressed = engine->mouse_coord_pressed.y;
            size_t mouse_x_released = engine->mouse_coord_released.x;
            size_t mouse_y_released = engine->mouse_coord_released.y;

            int delta_x = mouse_x_pressed - mouse_x_released;
            int delta_y = mouse_y_pressed - mouse_y_released;

            if (abs(delta_x) < w / 20.f && abs(delta_y) < (h - w / 10.f) / 20.f) {
                game_field->selector->texture = game_field->tex_selector_clutch;
                return false;
            }
            if (delta_x >= 0 && delta_y >= 0) {
                if (abs(delta_x) >= abs(delta_y)) {
                    e = grottans::event::left_released;
                } else {
                    e = grottans::event::up_released;
                }
            }
            if (delta_x >= 0 && delta_y < 0) {
                if (abs(delta_x) >= abs(delta_y)) {
                    e = grottans::event::left_released;
                } else {
                    e = grottans::event::down_released;
                }
            }
            if (delta_x < 0 && delta_y >= 0) {
                if (abs(delta_x) >= abs(delta_y)) {
                    e = grottans::event::right_released;
                } else {
                    e = grottans::event::up_released;
                }
            }
            if (delta_x < 0 && delta_y < 0) {
                if (abs(delta_x) >= abs(delta_y)) {
                    e = grottans::event::right_released;
                } else {
                    e = grottans::event::down_released;
                }
            }
        }

    }
    return true;
}

void extreme_state::handle_start_released_event(const size_t& i, const size_t& j)
{
    size_t selected_blocks = 0;
    if (game_field->gems[i][j]->motion == false) {
        game_field->unmotion_all();
        game_field->gems[i][j]->motion = true;
        game_field->selector->texture = game_field->tex_selector_clutch;
    } else {
        game_field->selector->texture = game_field->tex_selector;

        game_field->gems[i][j]->selected = true;

        if (game_field->gems[i][j]->color == palette::bomb) {
            selected_blocks = game_field->select_around_bomb(i, j);
        } else {
            selected_blocks = game_field->selecting_to_disappearing();
        }

        if (selected_blocks >= 3) {
            game_field->f_state = field::field_state::disappearing;

            if (context->sound) {
                sound_fall->play(
                    grottans::sound_buffer::properties::once);
            }

            if (selected_blocks > 15 && context->sound) {
                sound_destroy_big_form->play(
                    grottans::sound_buffer::properties::once);
            }
            size_t points = progress->blocks_to_points(selected_blocks);
            context->score += points;
            progress->increase_progress(points, context->level);
            progress->set_displayed_points(points);

            game_field->unselect_all();

        } else {
            game_field->unselect_all();
            game_field->undisappearing_all();
        }
    }
    progress->set_displayed_score(context->score);
}

void extreme_state::handle_left_released_event()
{
    game_field->selector->texture = game_field->tex_selector;

    size_t i = static_cast<size_t>(game_field->selector->position.y);
    size_t j = static_cast<size_t>(game_field->selector->position.x);

    if (game_field->gems[i][j]->motion == false) {
        if (game_field->selector->position.x > 0) {
            game_field->selector->position.x -= GameConfig::OFFSET;
        } else {
            game_field->selector->position.x = 9.f;
        }
        size_t combo = game_field->get_current_combo_blocks_number();
        size_t points = progress->blocks_to_points(combo);
        progress->set_combo_points(points);
    } else {
        if (game_field->can_flip(i, j, field::direction::left)) {
            game_field->gems[i][j]->state = block_state::fliping_over;
            game_field->gems[i][j]->flip_direction = block_direction::left;
            game_field->gems[i][j - 1]->state = block_state::fliping_under;
            game_field->gems[i][j - 1]->flip_direction = block_direction::right;

            game_field->f_draw_direction = field::draw_direction::clockwise;

            if (game_field->selector->position.x > 0) {
                game_field->selector->position.x -= GameConfig::OFFSET;
            } else {
                game_field->selector->position.x = 9.f;
            }
            if (context->sound) {
                sound_flip->play(grottans::sound_buffer::properties::once);
            }
        } else {
            if (context->sound) {
                sound_cant_flip->play(grottans::sound_buffer::properties::once);
            }
        }
        game_field->gems[i][j]->motion = false;
    }
}

void extreme_state::handle_right_released_event()
{
    game_field->selector->texture = game_field->tex_selector;

    size_t i = static_cast<size_t>(game_field->selector->position.y);
    size_t j = static_cast<size_t>(game_field->selector->position.x);

    if (game_field->gems[i][j]->motion == false) {
        if (game_field->selector->position.x < 9.f) {
            game_field->selector->position.x += GameConfig::OFFSET;
        } else {
            game_field->selector->position.x = 0.f;
        }
        size_t combo = game_field->get_current_combo_blocks_number();
        size_t points = progress->blocks_to_points(combo);
        progress->set_combo_points(points);
    } else {
        if (game_field->can_flip(i, j, field::direction::right)) {
            game_field->gems[i][j]->state = block_state::fliping_over;
            game_field->gems[i][j]->flip_direction = block_direction::right;
            game_field->gems[i][j + 1]->state = block_state::fliping_under;
            game_field->gems[i][j + 1]->flip_direction = block_direction::left;

            game_field->f_draw_direction = field::draw_direction::contr_clockwise;

            if (game_field->selector->position.x < 9.f) {
                game_field->selector->position.x += GameConfig::OFFSET;
            } else {
                game_field->selector->position.x = 0.f;
            }
            if (context->sound) {
                sound_flip->play(grottans::sound_buffer::properties::once);
            }
        } else {
            if (context->sound) {
                sound_cant_flip->play(grottans::sound_buffer::properties::once);
            }
        }
        game_field->gems[i][j]->motion = false;
    }
}

void extreme_state::handle_up_released_event()
{
    game_field->selector->texture = game_field->tex_selector;

    size_t i = static_cast<size_t>(game_field->selector->position.y);
    size_t j = static_cast<size_t>(game_field->selector->position.x);

    if (game_field->gems[i][j]->motion == false) {
        if (game_field->selector->position.y > 0) {
            game_field->selector->position.y -= GameConfig::OFFSET;
        } else {
            game_field->selector->position.y = 9.f;
        }
        size_t combo = game_field->get_current_combo_blocks_number();
        size_t points = progress->blocks_to_points(combo);
        progress->set_combo_points(points);
    } else {
        if (game_field->can_flip(i, j, field::direction::up)) {
            game_field->gems[i][j]->state = block_state::fliping_over;
            game_field->gems[i][j]->flip_direction = block_direction::up;
            game_field->gems[i - 1][j]->state = block_state::fliping_under;
            game_field->gems[i - 1][j]->flip_direction = block_direction::down;

            game_field->f_draw_direction = field::draw_direction::clockwise;

            if (game_field->selector->position.y > 0) {
                game_field->selector->position.y -= GameConfig::OFFSET;
            } else {
                game_field->selector->position.y = 9.f;
            }
            if (context->sound) {
                sound_flip->play(grottans::sound_buffer::properties::once);
            }
        } else {
            if (context->sound) {
                sound_cant_flip->play(grottans::sound_buffer::properties::once);
            }
        }
        game_field->gems[i][j]->motion = false;
    }
}

void extreme_state::handle_down_released_event()
{
    game_field->selector->texture = game_field->tex_selector;

    size_t i = static_cast<size_t>(game_field->selector->position.y);
    size_t j = static_cast<size_t>(game_field->selector->position.x);

    if (game_field->gems[i][j]->motion == false) {
        if (game_field->selector->position.y < 9) {
            game_field->selector->position.y += 1.f;
        } else {
            game_field->selector->position.y = 0.f;
        }
        size_t combo = game_field->get_current_combo_blocks_number();
        size_t points = progress->blocks_to_points(combo);
        progress->set_combo_points(points);
    } else {
        if (game_field->can_flip(i, j, field::direction::down)) {
            game_field->gems[i][j]->state = block_state::fliping_over;
            game_field->gems[i][j]->flip_direction = block_direction::down;
            game_field->gems[i + 1][j]->state = block_state::fliping_under;
            game_field->gems[i + 1][j]->flip_direction = block_direction::up;

            game_field->f_draw_direction = field::draw_direction::contr_clockwise;

            if (game_field->selector->position.y < 9) {
                game_field->selector->position.y += 1.f;
            } else {
                game_field->selector->position.y = 0.f;
            }
            if (context->sound) {
                sound_flip->play(grottans::sound_buffer::properties::once);
            }
        } else {
            if (context->sound) {
                sound_cant_flip->play(grottans::sound_buffer::properties::once);
            }
        }
        game_field->gems[i][j]->motion = false;
    }

}
