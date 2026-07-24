#include <fstream>

#include "classic_state.hxx"
#include "extreme_state.hxx"
#include "select_mode_state.hxx"

#define uni_ptr_sound std::unique_ptr<grottans::sound_buffer>

select_mode_state select_mode_state::m_select_mode_state;

select_mode_state::~select_mode_state()
{
    delete tex_back;
    delete tex_sound_on;
    delete tex_sound_off;
    delete tex_selector;
    delete block_back->v_buf;
    delete block_sound->v_buf;
    delete block_select->v_buf;

    delete sound_on;
}

bool select_mode_state::init(grottans::engine* e)
{
    engine = e;

    block_back = std::make_unique<block>(engine);
    block_select = std::make_unique<block>(engine);
    block_sound = std::make_unique<block>(engine);

    tex_back = engine->create_texture("./data/images/gui/select_game_type.png");
    tex_sound_on = engine->create_texture("./data/images/gui/sound_on.png");
    tex_sound_off = engine->create_texture("./data/images/gui/sound_off.png");
    tex_selector = engine->create_texture("./data/images/gui/main_select.png");

    block_back->texture = tex_back;
    block_select->texture = tex_selector;
    block_sound->texture = (context->sound) ? tex_sound_on : tex_sound_off;

    /// loading vertex_buffers from files
    /// tr0-1 - for background image
    /// tr2-3 - for classic mode button
    /// tr4-5 - for extreme mode button
    /// tr6-7 - for sound button
    /// tr8-9 - for load button
    auto text = engine->load_txt_and_filter_comments("./data/vertex_buffers/vert_buffers_for_full_monitor.txt");
    text >> vert_buf[0] >> vert_buf[1]
         >> vert_buf[2] >> vert_buf[3]
         >> vert_buf[4] >> vert_buf[5]
         >> vert_buf[6] >> vert_buf[7]
         >> vert_buf[8] >> vert_buf[9] ;

    block_back->v_buf = engine->create_vertex_buffer(&vert_buf[0], 2);

    v_buf_classic = engine->create_vertex_buffer(&vert_buf[2], 2);
    v_buf_extreme = engine->create_vertex_buffer(&vert_buf[4], 2);
    v_buf_load_save = engine->create_vertex_buffer(&vert_buf[8], 2);
    block_select->v_buf = v_buf_classic;

    block_sound->v_buf = engine->create_vertex_buffer(&vert_buf[6], 2);

    sound_on = engine->create_sound_buffer("./data/sounds/10_sound_on.wav");

    return EXIT_SUCCESS;
}

void select_mode_state::cleanup() {}

void select_mode_state::pause() {}

void select_mode_state::resume()
{
    context->level = 1;
    context->score = 0;
    context->score_in_the_end_of_level = 0;
}

void select_mode_state::sound_turn_on()
{
    sound_on->play(grottans::sound_buffer::properties::once);
    block_sound->texture = tex_sound_on;
    context->sound = true;
}

void select_mode_state::sound_turn_off()
{
    block_sound->texture = tex_sound_off;
    context->sound = false;
}

void select_mode_state::update_selector_position(
    grottans::engine* engine,
    grottans::event& e)
{
    size_t w = engine->get_window_width();
    size_t h = engine->get_window_height();

    // NDC button bounds from vertex buffer (same for any orientation;
    // engine->scale maps them to screen)
    struct btn { float lx, rx, ly, ry; };
    static constexpr btn sound   = { -0.05f,  0.05f, -0.200f, -0.100f };
    static constexpr btn classic = { -0.775f, -0.025f, -0.574f, -0.350f };
    static constexpr btn extreme = {  0.065f,  0.815f, -0.574f, -0.350f };
    static constexpr btn load    = { -0.43f,   0.480f, -0.829f, -0.605f };

    if (w >= h) { ///landscape mode
        ///handling sound button
        if (engine->is_mouse_clicked_in_coord(sound.lx, sound.rx, sound.ly, sound.ry)) {
            if (context->sound) {
                sound_turn_off();
            } else {
                sound_turn_on();
            }
        }
        ///classic button
        if (engine->is_mouse_clicked_in_coord(classic.lx, classic.rx, classic.ly, classic.ry)) {
            block_select->v_buf = v_buf_classic;
            context->mode = MODE::classic;
            e = grottans::event::start_released;
        }
        ///extreme button
        if (engine->is_mouse_clicked_in_coord(extreme.lx, extreme.rx, extreme.ly, extreme.ry)) {
            block_select->v_buf = v_buf_extreme;
            context->mode = MODE::extreme;
            e = grottans::event::start_released;
        }
        ///load_save button
        if (engine->is_mouse_clicked_in_coord(load.lx, load.rx, load.ly, load.ry)) {
            block_select->v_buf = v_buf_load_save;
            GameContext saved = settings->load_saved();
            context->mode = saved.mode;
            context->score = saved.score;
            context->level = saved.level;
            context->score_in_the_end_of_level = saved.score_in_the_end_of_level;
            context->load_saved_state = true;
            e = grottans::event::start_released;
        }
    }
    if (w < h) { ///portrait mode
        ///handling sound button
        if (engine->is_mouse_clicked_in_coord(sound.lx, sound.rx, sound.ly, sound.ry)) {
            if (context->sound) {
                sound_turn_off();
            } else {
                sound_turn_on();
            }
        }
        ///classic button
        if (engine->is_mouse_clicked_in_coord(classic.lx, classic.rx, classic.ly, classic.ry)) {
            block_select->v_buf = v_buf_classic;
            context->mode = MODE::classic;
            e = grottans::event::start_released;
        }
        ///extreme button
        if (engine->is_mouse_clicked_in_coord(extreme.lx, extreme.rx, extreme.ly, extreme.ry)) {
            block_select->v_buf = v_buf_extreme;
            context->mode = MODE::extreme;
            e = grottans::event::start_released;
        }
        ///load_save button
        if (engine->is_mouse_clicked_in_coord(load.lx, load.rx, load.ly, load.ry)) {
            block_select->v_buf = v_buf_load_save;
            GameContext saved = settings->load_saved();
            context->mode = saved.mode;
            context->score = saved.score;
            context->level = saved.level;
            context->score_in_the_end_of_level = saved.score_in_the_end_of_level;
            context->load_saved_state = true;
            e = grottans::event::start_released;
        }
    }
}

void select_mode_state::handle_events()
{
    grottans::event e;
    engine->input(e);

    if (e == grottans::event::mouse_left_pressed) {
        update_selector_position(engine, e);
    }
    switch (e) {
    case grottans::event::turn_off: {
        engine->loop = false;
        break;
    }
    case grottans::event::escape_released: {
        engine->loop = false;
        break;
    }
    case grottans::event::left_released: {
        block_select->v_buf = v_buf_classic;
        context->level = 1;
        context->score = 0;
        context->score_in_the_end_of_level = 0;
        context->mode = MODE::classic;
        context->load_saved_state = false;
        break;
    }
    case grottans::event::right_released: {
        block_select->v_buf = v_buf_extreme;
        context->level = 1;
        context->score = 0;
        context->score_in_the_end_of_level = 0;
        context->mode = MODE::extreme;
        context->load_saved_state = false;
        break;
    }
    case grottans::event::up_released: {
        if (context->sound) {
            sound_turn_off();
        } else {
            sound_turn_on();
        }
        break;
    }
    case grottans::event::down_released:{
        block_select->v_buf = v_buf_load_save;
        GameContext saved = settings->load_saved();
        context->mode = saved.mode;
        context->score = saved.score;
        context->level = saved.level;
        context->score_in_the_end_of_level = saved.score_in_the_end_of_level;
        context->load_saved_state = true;
        break;
    }
    case grottans::event::start_released: {
        ///transfer to level_complete_state
        engine->switch_to_state_and_resume(engine->get_state(grottans::state_id::level_complete));

        break;
    }
    default:
        break;
    }
}

void select_mode_state::update()
{
}

void select_mode_state::draw()
{
    block_back->draw();
    block_select->draw();
    block_sound->draw();

    engine->swap_buffers();
}
