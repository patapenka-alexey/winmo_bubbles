#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "picopng/picopng.hxx"
#include "include/engine.hxx"
#include "sound_buffer.hxx"

#include "SDL.h"

#define STB_IMAGE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "stb/stb_image.h"
#pragma GCC diagnostic pop

namespace grottans {

static void ndc_to_screen(float ndc_x, float ndc_y,
    int screen_w, int screen_h,
    float& sx, float& sy)
{
    sx = (ndc_x + 1.0f) / 2.0f * static_cast<float>(screen_w);
    sy = (1.0f - ndc_y) / 2.0f * static_cast<float>(screen_h);
}

static void render_quad_as_rect(SDL_Renderer* renderer, SDL_Texture* texture,
    const v2* vertices, int screen_w, int screen_h)
{
    float min_ndc_x = vertices[0].pos.x;
    float max_ndc_x = vertices[0].pos.x;
    float min_ndc_y = vertices[0].pos.y;
    float max_ndc_y = vertices[0].pos.y;
    float min_uv_u = vertices[0].uv.x;
    float max_uv_u = vertices[0].uv.x;
    float min_uv_v = vertices[0].uv.y;
    float max_uv_v = vertices[0].uv.y;

    for (int i = 1; i < 6; ++i) {
        float x = vertices[i].pos.x;
        float y = vertices[i].pos.y;
        min_ndc_x = std::min(min_ndc_x, x);
        max_ndc_x = std::max(max_ndc_x, x);
        min_ndc_y = std::min(min_ndc_y, y);
        max_ndc_y = std::max(max_ndc_y, y);

        min_uv_u = std::min(min_uv_u, vertices[i].uv.x);
        max_uv_u = std::max(max_uv_u, vertices[i].uv.x);
        min_uv_v = std::min(min_uv_v, vertices[i].uv.y);
        max_uv_v = std::max(max_uv_v, vertices[i].uv.y);
    }

    float dst_x_f, dst_y_f, dst_w_f, dst_h_f;
    ndc_to_screen(min_ndc_x, max_ndc_y, screen_w, screen_h, dst_x_f, dst_y_f);
    ndc_to_screen(max_ndc_x, min_ndc_y, screen_w, screen_h, dst_w_f, dst_h_f);

    SDL_Rect dst_rect;
    dst_rect.x = static_cast<int>(dst_x_f);
    dst_rect.y = static_cast<int>(dst_y_f);
    dst_rect.w = static_cast<int>(dst_w_f - dst_x_f);
    dst_rect.h = static_cast<int>(dst_h_f - dst_y_f);

    int tex_w = 0;
    int tex_h = 0;
    SDL_QueryTexture(texture, nullptr, nullptr, &tex_w, &tex_h);

    SDL_Rect src_rect;
    src_rect.x = static_cast<int>(min_uv_u * tex_w);
    src_rect.y = static_cast<int>(min_uv_v * tex_h);
    src_rect.w = static_cast<int>((max_uv_u - min_uv_u) * tex_w);
    src_rect.h = static_cast<int>((max_uv_v - min_uv_v) * tex_h);

    Uint8 r = static_cast<Uint8>(vertices[0].c.get_r() * 255.0f);
    Uint8 g = static_cast<Uint8>(vertices[0].c.get_g() * 255.0f);
    Uint8 b = static_cast<Uint8>(vertices[0].c.get_b() * 255.0f);
    Uint8 a = static_cast<Uint8>(vertices[0].c.get_a() * 255.0f);

    SDL_SetTextureColorMod(texture, r, g, b);
    SDL_SetTextureAlphaMod(texture, a);

    SDL_RenderCopy(renderer, texture, &src_rect, &dst_rect);
}

// texture_sdl2
class texture_sdl2 : public texture {
public:
    texture_sdl2(SDL_Renderer* renderer, const std::string& path)
        : file_path{ path }
    {
        membuf file_contents = grottans::open_load_file_to_membuf(path, "rb");

        int w = 0;
        int h = 0;
        int components = 0;
        unsigned char* image = stbi_load_from_memory(
            reinterpret_cast<unsigned char*>(file_contents.begin()),
            file_contents.size(), &w, &h, &components, 4);

        if (image == nullptr) {
            std::cerr << "error: can't load file: " << path << std::endl;
            throw std::runtime_error("can't load texture");
        }

        width = static_cast<std::uint32_t>(w);
        height = static_cast<std::uint32_t>(h);

        tex = SDL_CreateTexture(renderer,
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STATIC,
            w, h);
        if (tex == nullptr) {
            std::cerr << "error: SDL_CreateTexture failed: " << SDL_GetError()
                      << std::endl;
            stbi_image_free(image);
            throw std::runtime_error("can't create SDL texture");
        }

        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);

        SDL_UpdateTexture(tex, nullptr, image, w * 4);

        stbi_image_free(image);
    }

    ~texture_sdl2() override
    {
    }

    void destroy_sdl_texture()
    {
        if (tex != nullptr) {
            SDL_DestroyTexture(tex);
            tex = nullptr;
        }
    }

    SDL_Texture* get_sdl_texture() const { return tex; }

    std::uint32_t get_width() const final { return width; }
    std::uint32_t get_height() const final { return height; }

private:
    std::string file_path;
    SDL_Texture* tex = nullptr;
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

static std::array<std::string_view, 22> event_names = {
    { /// input events
        "left_pressed", "left_released", "right_pressed", "right_released",
        "up_pressed", "up_released", "down_pressed", "down_released",
        "escape_pressed", "escape_released", "start_pressed", "start_released",
        "button1_pressed", "button1_released", "button2_pressed",
        "button2_released", "mouse_motion", "mouse_left_pressed", "mouse_left_released",
        "mouse_right_pressed", "mouse_right_released",
        /// virtual console events
        "turn_off" }
};

struct bind {
    bind(std::string_view s, SDL_Keycode k, event pressed, event released, keys grottans_k)
        : key(k)
        , name(s)
        , event_pressed(pressed)
        , event_released(released)
        , grottans_key(grottans_k)
    {
    }

    SDL_Keycode key;
    std::string_view name;
    event event_pressed;
    event event_released;
    grottans::keys grottans_key;
};

const std::array<bind, 10> keys{
    { bind{ "up", SDLK_UP, event::up_pressed, event::up_released, keys::up },
        bind{ "left", SDLK_LEFT, event::left_pressed, event::left_released, keys::left },
        bind{ "down", SDLK_DOWN, event::down_pressed, event::down_released, keys::down },
        bind{ "right", SDLK_RIGHT, event::right_pressed, event::right_released, keys::right },
        bind{ "button1", SDLK_LCTRL, event::button1_pressed, event::button1_released, keys::button1 },
        bind{ "button2", SDLK_SPACE, event::button2_pressed, event::button2_released, keys::button2 },
#ifdef __ANDROID__
        bind{ "escape", SDLK_AC_BACK, event::escape_pressed, event::escape_released, keys::select },
#else
        bind{ "escape", SDLK_ESCAPE, event::escape_pressed, event::escape_released, keys::select },
#endif
        bind{ "start", SDLK_RETURN, event::start_pressed, event::start_released, keys::start },
        bind{ "mouse_pressed", SDL_MOUSEBUTTONDOWN, event::mouse_left_pressed, event::mouse_right_pressed, keys::mouse_pressed },
        bind{ "mouse_released", SDL_MOUSEBUTTONUP, event::mouse_left_released, event::mouse_right_released, keys::mouse_released } }
};

std::ostream& operator<<(std::ostream& stream, const event e)
{
    std::uint32_t value = static_cast<std::uint32_t>(e);
    std::uint32_t minimal = static_cast<std::uint32_t>(event::left_pressed);
    std::uint32_t maximal = static_cast<std::uint32_t>(event::turn_off);
    if (value >= minimal && value <= maximal) {
        stream << event_names[value];
        return stream;
    } else {
        throw std::runtime_error("too big event value");
    }
}

std::istream& operator>>(std::istream& is, vertex& v)
{
    is >> v.x;
    is >> v.y;

    is >> v.tx;
    is >> v.ty;

    return is;
}

std::istream& operator>>(std::istream& is, triangle& t)
{
    is >> t.v[0];
    is >> t.v[1];
    is >> t.v[2];
    return is;
}

std::istream& operator>>(std::istream& is, uv_pos& uv)
{
    is >> uv.u;
    is >> uv.v;
    return is;
}

vertex_buffer::~vertex_buffer() {}

class VertexBufferImpl : public vertex_buffer {
public:
    VertexBufferImpl(const tri2* tri, std::size_t n)
        : triangles(n)
    {
        assert(tri != nullptr);
        for (size_t i = 0; i < n; ++i) {
            triangles[i] = tri[i];
        }
    }

    ~VertexBufferImpl();

    const v2* data() const { return &triangles.data()->v[0]; }
    virtual size_t size() const { return triangles.size() * 3; }

private:
    std::vector<tri2> triangles;
};

VertexBufferImpl::~VertexBufferImpl() {}

bool check_input(const SDL_Event& e, const bind*& result)
{
    using namespace std;

    const auto it = find_if(begin(keys), end(keys), [&](const bind& b) {
        return b.key == e.key.keysym.sym;
    });

    if (it != end(keys)) {
        result = &(*it);
        return true;
    }
    return false;
}

class engine_impl : public engine {
public:
    std::string initialize();
    float get_time_from_init();
    bool load_texture(std::string_view);
    bool input(event& e);

    void disable_mouse_moution_event();
    void enable_mouse_moution_event();

    bool is_key_down(const enum keys key);

    texture* create_texture(const std::string& path);
    void destroy_texture(texture* t);
    vertex_buffer* create_vertex_buffer(const tri2*, const size_t&);
    void destroy_vertex_buffer(vertex_buffer*);

    sound_buffer* create_sound_buffer(std::string_view path);
    void destroy_sound_buffer(sound_buffer* sound);

    std::stringstream load_txt_and_filter_comments(std::string_view file);

    void render(const vertex_buffer&, texture*, const mat2x3&);

    void set_window_title(const char* name);
    void set_window_size(const size_t& w, const size_t& h);
    size_t get_window_width();
    size_t get_window_height();

    void swap_buffers();
    void uninitialize();

    void switch_to_state_and_resume(game_state*);

    void register_state(state_id, game_state*);
    game_state* get_state(state_id);

    bool is_mouse_clicked_in_coord(const float& lx, const float& rx, const float& ly, const float& ry);

    ~engine_impl();

    size_t screen_width = 0;
    size_t screen_height = 0;

private:
    static void audio_callback(void*, uint8_t*, int);
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    SDL_AudioDeviceID audio_device;
    SDL_AudioSpec audio_device_spec;
    std::vector<sound_buffer_impl*> sounds;
};

void engine_impl::disable_mouse_moution_event()
{
    SDL_EventState(SDL_MOUSEMOTION, SDL_IGNORE);
}
void engine_impl::enable_mouse_moution_event()
{
}

sound_buffer* engine_impl::create_sound_buffer(const std::string_view path)
{
    SDL_LockAudioDevice(audio_device);
    sound_buffer_impl* s = new sound_buffer_impl(path, audio_device, audio_device_spec);
    sounds.push_back(s);
    SDL_UnlockAudioDevice(audio_device);
    return s;
}
void engine_impl::destroy_sound_buffer(sound_buffer* sound)
{
    delete sound;
}

std::stringstream engine_impl::load_txt_and_filter_comments(std::string_view file)
{
    std::stringstream out;
    std::string line;

    grottans::membuf buf = grottans::open_load_file_to_membuf(file, "rb");
    std::istream in(&buf);

    if (!in) {
        throw std::runtime_error(std::string("can't open file: ") + file.data());
    }

    while (std::getline(in, line)) {
        size_t comment_pos = line.find("//");
        if (comment_pos != std::string::npos) {
            line = line.substr(0, comment_pos);
        }
        if (!line.empty()) {
            out << line << '\n';
        }
    }

    return out;
}

vertex_buffer* engine_impl::create_vertex_buffer(const tri2* triangles, const size_t& n)
{
    return new VertexBufferImpl(triangles, n);
}
void engine_impl::destroy_vertex_buffer(vertex_buffer* buffer) { delete buffer; }

bool engine_impl::is_key_down(const enum keys key)
{
    const auto it = std::find_if(begin(keys), end(keys),
        [&](const bind& b) { return b.grottans_key == key; });

    if (it != end(keys)) {
        const std::uint8_t* state = SDL_GetKeyboardState(nullptr);
        int sdl_scan_code = SDL_GetScancodeFromKey(it->key);
        return state[sdl_scan_code];
    }
    return false;
}

bool engine_impl::input(event& e)
{
    using namespace std;
    while (true) {
        SDL_Event sdl_event;
        if (SDL_PollEvent(&sdl_event)) {
            const bind* binding = nullptr;

            if (sdl_event.type == SDL_MOUSEBUTTONDOWN && sdl_event.button.button == SDL_BUTTON_LEFT) {
                e = grottans::event::mouse_left_pressed;
                this->mouse_coord_pressed.x = sdl_event.button.x;
                this->mouse_coord_pressed.y = sdl_event.button.y;
                return true;
            }

            if (sdl_event.type == SDL_MOUSEBUTTONUP && sdl_event.button.button == SDL_BUTTON_LEFT) {
                e = grottans::event::mouse_left_released;
                this->mouse_coord_released.x = sdl_event.button.x;
                this->mouse_coord_released.y = sdl_event.button.y;
                return true;
            }

            if (sdl_event.type == SDL_MOUSEBUTTONDOWN && sdl_event.button.button == SDL_BUTTON_RIGHT) {
                e = grottans::event::mouse_right_pressed;
                this->mouse_coord_pressed.x = sdl_event.button.x;
                this->mouse_coord_pressed.y = sdl_event.button.y;
                return true;
            }

            if (sdl_event.type == SDL_MOUSEBUTTONUP && sdl_event.button.button == SDL_BUTTON_RIGHT) {
                e = grottans::event::mouse_right_released;
                this->mouse_coord_released.x = sdl_event.button.x;
                this->mouse_coord_released.y = sdl_event.button.y;
                return true;
            }

            if (sdl_event.type == SDL_MOUSEMOTION) {
                e = grottans::event::mouse_motion;
                this->mouse_coord.x = sdl_event.motion.x;
                this->mouse_coord.y = sdl_event.motion.y;
                return true;
            }

            if (sdl_event.type == SDL_QUIT) {
                e = grottans::event::turn_off;
                return true;
            } else if (sdl_event.type == SDL_KEYDOWN) {
                if (check_input(sdl_event, binding)) {
                    e = binding->event_pressed;
                    return true;
                }
            } else if (sdl_event.type == SDL_KEYUP) {
                if (check_input(sdl_event, binding)) {
                    e = binding->event_released;
                    return true;
                }
            }
        }
        return false;
    }
}

bool engine_impl::load_texture(const std::string_view path)
{
    std::vector<unsigned char> png_file_in_memory;
    std::ifstream ifs(path.data(), std::ios_base::binary);
    if (!ifs) {
        return false;
    }
    ifs.seekg(0, std::ios_base::end);
    size_t pos_in_file = static_cast<size_t>(ifs.tellg());
    png_file_in_memory.resize(pos_in_file);
    ifs.seekg(0, std::ios_base::beg);
    if (!ifs) {
        return false;
    }

    ifs.read(reinterpret_cast<char*>(png_file_in_memory.data()), pos_in_file);
    if (!ifs.good()) {
        return false;
    }

    return true;
}

void engine_impl::render(const vertex_buffer& buff, texture* tex, const mat2x3& m)
{
    texture_sdl2* sdl2_tex = static_cast<texture_sdl2*>(tex);
    SDL_Texture* sdl_texture = sdl2_tex->get_sdl_texture();

    const v2* vertices = static_cast<const v2*>(buff.data());
    size_t num_vertices = buff.size();

    int w = static_cast<int>(screen_width);
    int h = static_cast<int>(screen_height);

    size_t num_quads = num_vertices / 6;

    for (size_t qi = 0; qi < num_quads; ++qi) {
        size_t base = qi * 6;
        v2 transformed[6];

        for (int vi = 0; vi < 6; ++vi) {
            const v2& src = vertices[base + vi];
            vec2 tpos = src.pos * m;
            transformed[vi].pos = tpos;
            transformed[vi].uv = src.uv;
            transformed[vi].c = src.c;
        }

        render_quad_as_rect(renderer, sdl_texture, transformed, w, h);
    }
}

void engine_impl::set_window_title(const char* name)
{
    SDL_SetWindowTitle(window, name);
}

void engine_impl::set_window_size(const size_t& w, const size_t& h)
{
    if (w <= 0 || h <= 0) {
        throw std::runtime_error(std::string("can't set the screen size: incorrect numbers"));
    }
    screen_width = w;
    screen_height = h;
    scale = grottans::mat2x3::scale(1.f, 1.f);
}

float engine_impl::get_time_from_init()
{
    std::uint32_t ms_from_library_initialization = SDL_GetTicks();
    float seconds = ms_from_library_initialization * 0.001f;
    return seconds;
}

texture* engine_impl::create_texture(const std::string& path)
{
    return new texture_sdl2(renderer, path);
}

void engine_impl::destroy_texture(texture* t)
{
    texture_sdl2* sdl2_tex = static_cast<texture_sdl2*>(t);
    sdl2_tex->destroy_sdl_texture();
    delete t;
}

void engine_impl::swap_buffers()
{
    SDL_RenderPresent(renderer);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
}

void engine_impl::uninitialize()
{
    for (size_t i = 0; i < states.size(); i++) {
        if (states[i] && states_initialized[i]) {
            states[i]->cleanup();
            states_initialized[i] = false;
        }
    }

    if (renderer != nullptr) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
}

static bool already_exist = false;

engine* create_engine()
{
    if (already_exist) {
        throw std::runtime_error("engine already exist");
    }
    engine* result = new engine_impl();
    already_exist = true;
    return result;
}

void destroy_engine(engine* e)
{
    if (already_exist == false) {
        throw std::runtime_error("engine not created");
    }
    if (nullptr == e) {
        throw std::runtime_error("e is nullptr");
    }
    delete e;
}

std::string engine_impl::initialize()
{
    using namespace std;

    loop = true;

    stringstream serr;

    const int init_result = SDL_Init(
        SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_JOYSTICK | SDL_INIT_HAPTIC | SDL_INIT_GAMECONTROLLER);
    if (init_result != 0) {
        const char* err_message = SDL_GetError();
        std::cerr << "error: initialization failed: " << err_message << std::endl;
    }

    SDL_DisplayMode DM;
    SDL_GetCurrentDisplayMode(0, &DM);
    std::cout << "Screen refresh rate: " << DM.refresh_rate << std::endl;
    size_t w = static_cast<size_t>(DM.w);
    size_t h = static_cast<size_t>(DM.h);

#if defined(__unix__) && !defined(__ANDROID__)
    screen_height = h / 2;
    screen_width = w / 2;
    if (w > h) {
        scale = grottans::mat2x3::scale(screen_height / (double)screen_width, 1.f);
    } else {
        scale = grottans::mat2x3::scale(1.f, screen_width / (double)screen_height);
    }

    window = SDL_CreateWindow("WinMo Bubbles",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screen_width, screen_height,
        0);
#endif
#ifdef _WIN32
    screen_height = h / 2;
    screen_width = w / 2;
    if (w > h) {
        scale = grottans::mat2x3::scale(screen_height / (double)screen_width, 1.f);
    } else {
        scale = grottans::mat2x3::scale(1.f, screen_width / (double)screen_height);
    }

    window = SDL_CreateWindow("WinMo Bubbles",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screen_width, screen_height,
        0);
#endif
#ifdef __ANDROID__
    screen_height = h;
    screen_width = w;
    if (w > h) {
        scale = grottans::mat2x3::scale(h / (double)w, 1.f);
    } else {
        scale = grottans::mat2x3::scale(1.f, w / (double)h);
    }

    window = SDL_CreateWindow("WinMo Bubbles",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, screen_width, screen_height,
        0);
#endif

    if (window == nullptr) {
        const char* err_message = SDL_GetError();
        std::cerr << "error: Create Window failed: " << err_message << std::endl;
        SDL_Quit();
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == nullptr) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (renderer == nullptr) {
        const char* err_message = SDL_GetError();
        std::cerr << "error: Create Renderer failed: " << err_message << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);

    audio_device_spec.freq = 48000;
    audio_device_spec.format = AUDIO_S16LSB;
    audio_device_spec.channels = 2;
    audio_device_spec.samples = 4096;
    audio_device_spec.callback = nullptr;
    audio_device_spec.userdata = this;

    const char* OS = SDL_GetPlatform();
    std::cout << "AUDIO platform: " << OS << std::endl << std::flush;

    const int num_audio_drivers = SDL_GetNumAudioDrivers();
    std::string selected_audio_driver;
    std::vector<std::string> vec_audio_drivers;

    std::cout << "Audio drivers (" << num_audio_drivers << "):" << std::endl;
    for (int i = 0; i < num_audio_drivers; ++i) {
        std::string tmp_audio_driver_name = SDL_GetAudioDriver(i);
        vec_audio_drivers.push_back(tmp_audio_driver_name);
        std::cout << "\t" << i << ": " << tmp_audio_driver_name << '\n';
    }
    std::cout << std::flush;

    for (auto x : vec_audio_drivers) {
        if (0 != SDL_AudioInit(x.c_str())) {
            std::cout << "\tCan't init SDL Audio with driver: " << x << std::endl << std::flush;
            continue;
        } else {
            std::cout << "SDL Audio system is initialized with driver: " << x << std::endl << std::flush;
        }

        selected_audio_driver = x;

        if (0 == strncmp(OS, "Windows", 7) && x == "winmm") {
            break;
        }

        if ((0 == strncmp(OS, "Linux", 5) || 0 == strncmp(OS, "Android", 7)) &&
            (x == "pulseaudio" || x == "alsa")) {
            break;
        }

        break;
    }

    std::cout << "Selected driver: '" << selected_audio_driver << "' for " << OS
              << std::endl;

    const int num_audio_devices = SDL_GetNumAudioDevices(SDL_FALSE);

    std::cout << "Audio devices (" << num_audio_devices << "):" << std::endl;
    if (num_audio_devices > 0) {
        for (int i = 0; i < num_audio_devices; ++i) {
            std::cout << "\t" << i << ": " << SDL_GetAudioDeviceName(i, SDL_FALSE) << std::endl;
        }
    }
    std::cout << std::flush;

    audio_device = SDL_OpenAudioDevice(nullptr, 0, &audio_device_spec,
        &audio_device_spec, SDL_AUDIO_ALLOW_ANY_CHANGE);

    if (audio_device != 0) {
        std::cout << "Selected audio device: default"
                  << std::endl
                  << "\tfreq:     " << audio_device_spec.freq << '\n'
                  << "\tformat:   " << get_sound_format_name(audio_device_spec.format) << '\n'
                  << "\tchannels: " << static_cast<uint32_t>(audio_device_spec.channels) << '\n'
                  << "\tsamples:  " << audio_device_spec.samples << '\n'
                  << std::flush;
        SDL_PauseAudioDevice(audio_device, SDL_FALSE);
    }
    else {
        std::cerr << "Failed to open default audio device: " << SDL_GetError() << std::endl;
        for (int i = 0; i < num_audio_devices; ++i) {
            const char* default_audio_device_name = SDL_GetAudioDeviceName(i, SDL_FALSE);
            audio_device = SDL_OpenAudioDevice(default_audio_device_name, 0, &audio_device_spec,
                &audio_device_spec, SDL_AUDIO_ALLOW_ANY_CHANGE);

            if (audio_device == 0) {
                std::cerr << "\t\tfailed open audio device - " << SDL_GetError() << std::endl;
                continue;
            } else {
                std::cout << "Selected audio device: " << default_audio_device_name
                          << std::endl
                          << "\tfreq:     " << audio_device_spec.freq << '\n'
                          << "\tformat:   " << get_sound_format_name(audio_device_spec.format) << '\n'
                          << "\tchannels: " << static_cast<uint32_t>(audio_device_spec.channels) << '\n'
                          << "\tsamples:  " << audio_device_spec.samples << '\n'
                          << std::flush;

                SDL_PauseAudioDevice(audio_device, SDL_FALSE);
                break;
            }
        }
    }

    return "";
}

void engine_impl::audio_callback(void* engine_ptr, uint8_t* stream,
    int stream_size)
{
    std::fill_n(stream, stream_size, '\0');

    engine_impl* e = static_cast<engine_impl*>(engine_ptr);

    for (sound_buffer_impl* snd : e->sounds) {
        if (snd->is_playing) {
            uint32_t rest = snd->length - snd->current_index;
            uint8_t* current_buff = &snd->buffer[snd->current_index];

            if (rest <= static_cast<uint32_t>(stream_size)) {
                SDL_MixAudioFormat(stream, current_buff,
                    e->audio_device_spec.format, rest,
                    SDL_MIX_MAXVOLUME);
                snd->current_index += rest;
            } else {
                SDL_MixAudioFormat(
                    stream, current_buff, e->audio_device_spec.format,
                    static_cast<uint32_t>(stream_size), SDL_MIX_MAXVOLUME);
                snd->current_index += static_cast<uint32_t>(stream_size);
            }

            if (snd->current_index == snd->length) {
                if (snd->is_looped) {
                    snd->current_index = 0;
                } else {
                    snd->is_playing = false;
                }
            }
        }
    }
}

size_t engine_impl::get_window_width()
{
    return screen_width;
}
size_t engine_impl::get_window_height()
{
    return screen_height;
}

void engine_impl::switch_to_state_and_resume(game_state* state)
{
    current_state->pause();
    current_state = state;
    current_state->resume();
}

void engine_impl::register_state(state_id id, game_state* state)
{
    size_t idx = static_cast<size_t>(id);
    states[idx] = state;
    states_initialized[idx] = false;
}

game_state* engine_impl::get_state(state_id id)
{
    size_t idx = static_cast<size_t>(id);
    if (!states_initialized[idx]) {
        states[idx]->init(this);
        states_initialized[idx] = true;
    }
    return states[idx];
}

bool engine_impl::is_mouse_clicked_in_coord(const float& lx, const float& rx, const float& ly, const float& ry)
{
    float w = screen_width;
    float h = screen_height;
    size_t m_x = mouse_coord_pressed.x;
    size_t m_y = mouse_coord_pressed.y;
    return ((m_y > ly * h) && (m_y < ry * h) && (m_x > lx * w) && (m_x < rx * w));
}

engine_impl::~engine_impl()
{
}

game_state::~game_state() {}

} // end of namespace grottans
