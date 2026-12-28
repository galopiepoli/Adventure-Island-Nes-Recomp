#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "Game.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <cstdlib>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif
#include <memory>
#include <stdexcept>

using Nes::Core::Game;
using Frame = std::array<std::uint32_t,256*240>;

struct Keyboard {
    std::array<bool,SDL_NUM_SCANCODES> held{};
    unsigned read() const {
        unsigned v = 0;
        if (held[SDL_SCANCODE_X] || held[SDL_SCANCODE_SPACE]) v |= Game::Jump;
        if (held[SDL_SCANCODE_Z]) v |= Game::Run;
        if (held[SDL_SCANCODE_RSHIFT] || held[SDL_SCANCODE_TAB]) v |= Game::Select;
        if (held[SDL_SCANCODE_RETURN] || held[SDL_SCANCODE_KP_ENTER]) v |= Game::Start;
        if (held[SDL_SCANCODE_UP] != held[SDL_SCANCODE_DOWN])
            v |= held[SDL_SCANCODE_UP] ? Game::Up : Game::Down;
        if (held[SDL_SCANCODE_LEFT] != held[SDL_SCANCODE_RIGHT])
            v |= held[SDL_SCANCODE_LEFT] ? Game::Left : Game::Right;
        return v;
    }
};

// Exercise the actual SDL event queue, CNROM bank switching and display path.
static void testKeys(unsigned frame) {
    auto key = [](SDL_Scancode code, bool down) {
        SDL_Event e{};
        e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
        e.key.keysym.scancode = code;
        if (SDL_PushEvent(&e)!=1) throw std::runtime_error(SDL_GetError());
    };
    if (frame==320 || frame==326) key(SDL_SCANCODE_RETURN,frame==320);
    if (frame>=410) {
        if (frame==410) key(SDL_SCANCODE_RIGHT,true);
        key(SDL_SCANCODE_Z,frame%14 < 12);
        key(SDL_SCANCODE_X,frame%43 < 25);
    }
}

static int play(bool test, const std::string& romPath) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER)) throw std::runtime_error(SDL_GetError());
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
    auto window = SDL_CreateWindow("Adventure Island Classic", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,768,720,SDL_WINDOW_RESIZABLE | (test?SDL_WINDOW_HIDDEN:SDL_WINDOW_SHOWN));
    if (!window) throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(window,256,240);
    auto renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if (!renderer) throw std::runtime_error(SDL_GetError());
    auto texture=SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,256,240);
    if (!texture) throw std::runtime_error(SDL_GetError());

    SDL_AudioSpec spec{};
    spec.freq=Game::rate;
    spec.channels=1;
    spec.format=AUDIO_S16SYS;
    spec.samples=512;
    SDL_AudioDeviceID audio=0;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) audio=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
    if (audio) SDL_PauseAudioDevice(audio,0);
    else if (test) throw std::runtime_error(SDL_GetError());
    else SDL_SetWindowTitle(window,"Adventure Island Classic (sin audio)");

    auto game=std::make_unique<Game>(romPath);
    auto pixels=std::make_unique<Frame>();
    Keyboard keys;
    bool done=false,full=false,muted=false,suspended=false;
    unsigned frame=0;
    const double clockHz=double(SDL_GetPerformanceFrequency());
    const double period=clockHz/Game::fps;
    double next=double(SDL_GetPerformanceCounter());
    while (!done) {
        if (test) testKeys(frame);
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_QUIT) done=true;
            if (e.type==SDL_WINDOWEVENT && !test) {
                if (e.window.event==SDL_WINDOWEVENT_FOCUS_LOST) {
                    keys={};
                    suspended=true;
                    if (audio) SDL_ClearQueuedAudio(audio);
                }
                if (e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED) {
                    suspended=false;
                    next=double(SDL_GetPerformanceCounter());
                }
            }
            if (e.type!=SDL_KEYUP && e.type!=SDL_KEYDOWN) continue;
            auto code=e.key.keysym.scancode;
            if (unsigned(code)<keys.held.size()) keys.held[code]=e.type==SDL_KEYDOWN;
            if (e.type!=SDL_KEYDOWN || e.key.repeat) continue;
            switch (code) {
                case SDL_SCANCODE_ESCAPE: done=true; break;
                case SDL_SCANCODE_F11:
                    if (SDL_SetWindowFullscreen(window,full?0:SDL_WINDOW_FULLSCREEN_DESKTOP)==0) {
                        full=!full;
                        SDL_ShowCursor(full ? SDL_DISABLE : SDL_ENABLE);
                    }
                    break;
                case SDL_SCANCODE_F2:
                    game=std::make_unique<Game>(romPath);
                    if (audio) SDL_ClearQueuedAudio(audio);
                    break;
                case SDL_SCANCODE_M:
                    muted=!muted;
                    if (audio) SDL_ClearQueuedAudio(audio);
                    break;
                default: break;
            }
        }
        if (done) break;
        if (suspended) { SDL_Delay(20); continue; }
        game->step(keys.read());
        if (audio && !muted) {
            if (SDL_GetQueuedAudioSize(audio)>Game::rate/4) SDL_ClearQueuedAudio(audio);
            if (SDL_QueueAudio(audio,game->audio,game->count*2)) throw std::runtime_error(SDL_GetError());
        }
        game->render(pixels->data());
        int w=0,h=0;
        SDL_GetRendererOutputSize(renderer,&w,&h);
        int factor=std::max(1,std::min(w/256,h/240));
        SDL_Rect dest{(w-factor*256)/2,(h-factor*240)/2,factor*256,factor*240};
        if (SDL_UpdateTexture(texture,nullptr,pixels->data(),256*4) ||
            SDL_RenderClear(renderer) || SDL_RenderCopy(renderer,texture,nullptr,&dest))
            throw std::runtime_error(SDL_GetError());
        SDL_RenderPresent(renderer);

        if (test && frame==750) {
            auto hash=[](const void* data, size_t length) {
                unsigned h=2166136261u;
                auto p=static_cast<const unsigned char*>(data);
                while (length--) h=(h ^ *p++)*16777619u;
                return h;
            };
            if (hash(game->ppu.GetScreen().pixels,256*240*2)!=0xf67c09feu ||
                hash(game->cpu.GetRam(),2048)!=0x0ed99f61u ||
                hash(game->audio,game->count*2)!=0x84d707bfu)
                throw std::runtime_error("Diferencia en el cuadro 750");
            std::puts("OK: SDL 751 frames");
            done=true;
        }
        ++frame;
        if (!test) {
            next+=period;
            if (next+period*3<SDL_GetPerformanceCounter()) next=double(SDL_GetPerformanceCounter());
            while (double(SDL_GetPerformanceCounter()) < next) {
                double remaining=(next-double(SDL_GetPerformanceCounter()))*1000/clockHz;
                if (remaining>1.5) SDL_Delay(unsigned(remaining-0.5));
                else SDL_Delay(0);
            }
        }
    }
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return 0;
}
int main(int argc, char** argv) {
    bool test=argc>1 && std::strcmp(argv[1],"--test")==0;
    std::string romPath;
    if (test) { if (const char* path=std::getenv("ROM_PATH")) romPath=path; }
    else if (argc>1) romPath=argv[1];
#ifdef _WIN32
    else {
        char path[32768]{};
        OPENFILENAMEA dialog{}; dialog.lStructSize=sizeof(dialog); dialog.lpstrFile=path;
        dialog.nMaxFile=sizeof(path); dialog.lpstrFilter="ROM NES (*.nes)\0*.nes\0Todos (*.*)\0*.*\0";
        dialog.lpstrTitle="Selecciona Adventure Island Classic (Europe).nes";
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if (!GetOpenFileNameA(&dialog)) return 0;
        romPath=path;
    }
#else
    else { std::cout << "Ruta de Adventure Island Classic (Europe).nes: " << std::flush; std::getline(std::cin,romPath); }
#endif
    int status=1;
    try { if (romPath.empty()) throw std::runtime_error("Indica la ruta de la ROM."); status=play(test,romPath); }
    catch (const std::exception& ex) {
        std::fprintf(stderr,"%s\n",ex.what());
        if (!test) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Adventure Island Classic",ex.what(),nullptr);
    }
    SDL_Quit();
    return status;
}
