#include "include/file_operations.hxx"

#include "SDL.h"

#ifdef __ANDROID__
#include <android/log.h>
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, "WinMoBubbles", __VA_ARGS__)
#else
#define LOGD(...)
#endif

namespace grottans {

static std::string clean_android_path(std::string_view path)
{
    std::string result(path);
    if (result.size() >= 2 && result[0] == '.' && result[1] == '/')
        result = result.substr(2);
    return result;
}

// extract filename from path (e.g. "data/config/settings.ini" → "settings.ini")
static std::string filename_from_path(std::string_view path)
{
    auto pos = path.rfind('/');
    if (pos != std::string_view::npos)
        return std::string(path.substr(pos + 1));
    return std::string(path);
}

// per-user writable location for runtime files (settings/saves), so the game
// works even when it is installed system-wide into a read-only directory
// (e.g. deb package → /opt/WinMoBubbles). Returns "" if no user dir is available.
static std::string user_data_path(std::string_view path)
{
    std::string result;
    if (char* pref = SDL_GetPrefPath("grottans", "winmobubbles")) {
        result = pref + filename_from_path(clean_android_path(path));
        SDL_free(pref);
    }
    return result;
}

/*! \brief open and load whole file
    \param[in] path - path to file
    \param[in] mode - mode of file opening 'rb', etc.
    \return grottans::membuf
*/
membuf open_load_file_to_membuf(std::string_view path, const std::string& mode) 
{
    SDL_RWops* io = nullptr;
    // try per-user writable location first (for previously saved files)
    std::string writable_path = user_data_path(path);
    if (!writable_path.empty()) {
        io = SDL_RWFromFile(writable_path.c_str(), mode.c_str());
        if (io)
            LOGD("READ from writable: %s", writable_path.c_str());
        else
            LOGD("READ writable MISS: %s, falling back to install path", writable_path.c_str());
    }
    // fall back to the bundled/install location
    if (!io) {
        std::string bundled_path = clean_android_path(path);
        io = SDL_RWFromFile(bundled_path.c_str(), mode.c_str());
        LOGD("READ from install path: %s", bundled_path.c_str());
    }
    if (nullptr == io) {
        throw std::runtime_error("can't load file: " + std::string(path));
    }

    Sint64 file_size = io->size(io);
    if (-1 == file_size) {
        throw std::runtime_error("can't determine size of file: " + std::string(path));
    }
    size_t size = static_cast<size_t>(file_size);
    std::unique_ptr<char[]> mem = std::make_unique<char[]>(size);

    size_t num_readed_objects = io->read(io, mem.get(), size, 1);
    if (num_readed_objects != 1) {
        throw std::runtime_error("can't read all content from file: " + std::string(path));
    }

    if (0 != io->close(io)) {
        throw std::runtime_error("failed close file: " + std::string(path));
    }
    return membuf(std::move(mem), size);
}

/*! \brief filter parts of all lines after comment
    \param[in] data - grottans::membuf
    \param[in] comment - string which represent a comment
    \return std::stringstream
*/
std::stringstream filter_comments_in_membuf(membuf& data, const std::string& comment)
{
    std::stringstream out;
    std::string line;
    std::istream in(&data);

    while (std::getline(in, line)) {
        size_t comment_pos = line.find(comment);
        if (comment_pos != std::string::npos) {
            line = line.substr(0, comment_pos);
        }
        if (!line.empty()) {
            out << line << '\n';
        }
    }

    return out;
}

/*! \brief save file into filesystem
    \param[in] path - path to file
    \param[in] input_ss - stringstream with data
    \return EXIT_SUCCESS or runtime error
*/
int save_file_from_sstream(const std::string& path, std::stringstream input_ss)
{
    std::string actual_path = user_data_path(path);
    if (actual_path.empty()) {
        actual_path = path;
        LOGD("SAVE to install path (no user data dir): %s", actual_path.c_str());
    } else {
        LOGD("SAVE to: %s (from %s)", actual_path.c_str(), path.c_str());
    }

    SDL_RWops* output = SDL_RWFromFile(actual_path.c_str(), "w");
    if(!output){
        LOGD("SAVE OPEN FAILED for: %s", actual_path.c_str());
        throw std::runtime_error("Cannot open: " + path);
    }
    std::string tmp = input_ss.rdbuf()->str();
    size_t size = tmp.size();
    const char* tmp_char = tmp.c_str();


    // on Android you need to create local file before write on if !!!
    // see app/jni/src/thirdparty/SDL2-2.0.16/src/core/android/SDL_android.c:1889


    if(SDL_RWwrite(output, (const void*)tmp_char, size, 1)){
        std::cout << "\n File saved!\n" << actual_path << std::endl;
    } else {
        throw std::runtime_error("Cannot write into: " + path);
    }

    SDL_RWclose(output);

    return EXIT_SUCCESS;
}

} // end of the namespace