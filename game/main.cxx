#include <memory>
#include <exception>
#include <cstdio>

#include "game.hxx"

#include "SDL.h"

#ifdef __ANDROID__
#include <android/log.h>
#define LOGV(...) __android_log_print(ANDROID_LOG_VERBOSE, "WinMoBubbles", __VA_ARGS__)
#else
#define LOGV(...) SDL_Log(__VA_ARGS__)
#endif

int main(int /*argc*/, char** /*argv*/)
{
    LOGV("main() entered");

    // write marker file to confirm main() was reached
    if (char* pref = SDL_GetPrefPath("grottans", "winmobubbles")) {
        std::string path = std::string(pref) + "started.marker";
        if (FILE* f = fopen(path.c_str(), "w")) {
            fprintf(f, "main() entered\n");
            fclose(f);
        }
        SDL_free(pref);
    }

    try {
        std::unique_ptr<game> g = std::make_unique<game>();
        g->run();
    } catch (std::exception const& e) {
        LOGV("Fatal error: %s", e.what());

        if (char* pref = SDL_GetPrefPath("grottans", "winmobubbles")) {
            std::string path = std::string(pref) + "crash.log";
            if (FILE* f = fopen(path.c_str(), "w")) {
                fprintf(f, "Fatal error: %s\n", e.what());
                fclose(f);
            }
            SDL_free(pref);
        }

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
