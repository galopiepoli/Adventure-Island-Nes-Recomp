#include "../src/Game.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <exception>
using Nes::Core::Game;

static unsigned digest(const void* data, size_t length) {
    unsigned h = 2166136261u;
    auto p = static_cast<const unsigned char*>(data);
    while (length--) h = (h ^ *p++) * 16777619u;
    return h;
}

static unsigned script(int frame, int scenario) {
    if (scenario == 0) return 0;
    if (frame >= 320 && frame < 326) return Game::Start;
    if (frame < 410) return 0;
    if (scenario == 2) return Game::Right;
    if (scenario == 3 && frame>=750 && frame<851)
        return (frame<756 || frame>=845) ? Game::Start : 0;
    return Game::Right | (frame%14 < 12 ? Game::Run:0) | (frame%43 < 25 ? Game::Jump:0);
}
int main(int argc, char** argv) {
    const char* path = std::getenv("ROM_PATH");
    if (!path) { std::fprintf(stderr,"Define ROM_PATH con la ruta de la ROM.\n"); return 2; }
    auto game = std::make_unique<Game>(path);
    int n = argc>1 ? std::atoi(argv[1]) : 1200;
    int scenario = argc>2 ? std::atoi(argv[2]) : 1;
    for (int i=0;i<n;++i) {
        unsigned input = script(i,scenario);
        // Test builds only. Change the location during the round card,
        // before $BB13 uses area*4 + round to choose the level.
        const bool late = scenario>=42 && scenario<50;
        const int level = late ? 4*(scenario-42)+3 : scenario-10;
        if (i==335 && scenario>=10 && scenario<50) {
            auto& ram = game->cpu.GetRam();
            ram[0x37] = level/4;
            ram[0x38] = level%4;
            if (late) ram[0x39] = 3;
        }
        try { game->step(input); }
        catch (const std::exception& e) { std::fprintf(stderr,"Frame %d: %s\n",i,e.what()); return 1; }
        auto& ram = game->cpu.GetRam();
        auto& pixels = game->ppu.GetScreen().pixels;
        if (i==520 && scenario>=10 && scenario<50 && (ram[0x51]!=level || (late && ram[0x39]!=3))) {
            std::fprintf(stderr,"Expected level %d, got %d\n",level,ram[0x51]); return 3;
        }
        if (argc>3 && !std::strcmp(argv[3],"raw")) {
            const unsigned state[] = {game->cpu.GetPC(),game->cpu.GetCycles(),game->count};
            std::fwrite(state,sizeof state,1,stdout);
            std::fwrite(ram,2048,1,stdout);
            std::fwrite(pixels,256*240*2,1,stdout);
            std::fwrite(game->audio,2,game->count,stdout);
            continue;
        }
        std::printf("%05d %02x %04x %04x %08x %08x %08x %u %02x %02x %02x %02x\n",
            i,input,game->cpu.GetPC(),game->cpu.GetCycles(),digest(ram,2048),
            digest(pixels,256*240*2),digest(game->audio,game->count*2),game->count,
            ram[8],ram[0x39],ram[0x3f],ram[0x40]);
        if (argc>3 && i%25==0) {
            char name[128];
            std::snprintf(name,sizeof name,"%s/%05d.ppm",argv[3],i);
            FILE* f=std::fopen(name,"wb");
            if(!f) return 2;
            std::uint32_t image[256*240];
            game->render(image);
            std::fprintf(f,"P6\n256 240\n255\n");
            for (auto c:image) { std::fputc(c>>16,f); std::fputc(c>>8,f); std::fputc(c,f); }
            std::fclose(f);
        }
    }
}
