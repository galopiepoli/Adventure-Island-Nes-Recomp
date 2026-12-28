#include "Game.hpp"
#include "api/NstApiSound.hpp"
#include "api/NstApiUser.hpp"
#include "NstSha1.hpp"
#include <fstream>
#include <iterator>
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace Nes::Api { User::EventCaller User::eventCallback; }
namespace Nes::Core {
Sound::Output::Locker Sound::Output::lockCallback;
Sound::Output::Unlocker Sound::Output::unlockCallback;

Game::Game(const std::string& romPath) : ppu(cpu) {
    std::ifstream input(romPath, std::ios::binary);
    if (!input) throw std::runtime_error("No se pudo abrir la ROM: " + romPath);
    std::vector<byte> rom((std::istreambuf_iterator<char>(input)), {});
    static const byte header[] = {0x4e,0x45,0x53,0x1a,0x02,0x04,0x31,0x00,0x00,0x00,0x33,0x00,0x00,0x00,0x00,0x00};
    if (rom.size()!=65552 || !std::equal(header,header+16,rom.begin()))
        throw std::runtime_error("ROM incompatible. Se requiere Adventure Island Classic (Europe).nes sin modificar.");
    Sha1::Key hash;
    Sha1::Compute(hash,rom.data()+16,65536);
    const auto& digest=hash.GetDigest();
    const dword expected[] = {0x6a8747a4,0xa6f9f0fa,0x35e66ed1,0x2f8ad802,0x7911b302};
    if (!std::equal(digest,digest+5,expected))
        throw std::runtime_error("ROM incompatible. Se requiere Adventure Island Classic (Europe).nes sin modificar.");
    std::copy_n(rom.begin()+16,32768,program.begin());
    std::copy_n(rom.begin()+32784,32768,graphics.begin());
    cpu.SetModel(CPU_RP2A07);
    ppu.SetModel(PPU_RP2C07, true);
    cpu.GetApu().SetSampleRate(rate);
    cpu.Reset(true);
    cpu.Map(0x4016).Set(this, &Game::Peek_Pad, &Game::Poke_Latch);
    cpu.Map(0x4017).Set(this, &Game::Peek_Pad, &Game::Poke_FrameControl);
    cpu.Map(0x8000,0xffff).Set(this, &Game::Peek_Program, &Game::Poke_Bank);
    ppu.GetChrMem().Source().Set(Ram::ROM,true,false,graphics.size(),graphics.data());
    ppu.Reset(true,true);
    ppu.SetMirroring(Ppu::NMT_V);
    ppu.GetChrMem().SwapBank<SIZE_8K,0>(0);
    cpu.Boot(true);
}

NES_PEEK_A(Game,Program) { return program[address & 0x7fff]; }
NES_POKE_AD(Game,Bank) {
    ppu.Update();
    ppu.GetChrMem().SwapBank<SIZE_8K,0>(data & program[address & 0x7fff] & 3);
}
NES_PEEK_A(Game,Pad) {
    cpu.Update(address);
    unsigned bit = 0;
    if (address == 0x4016) {
        bit = (strobe ? buttons : shift) & 1;
        if (!strobe) shift = (shift >> 1) | 128;
    }
    return (cpu.GetBusData() & 0xe0) | bit;
}
NES_POKE_D(Game,Latch) {
    cpu.Update();
    if (strobe && !(data & 1)) shift = buttons;
    strobe = data & 1;
}
NES_POKE_D(Game,FrameControl) { cpu.GetApu().WriteFrameCtrl(data); }

void Game::step(unsigned input) {
    buttons = input;
    Sound::Output sound(audio, sizeof audio / sizeof *audio);
    ppu.BeginFrame();
    cpu.ExecuteFrame(&sound);
    ppu.EndFrame();
    cpu.EndFrame();
    count = sound.length[0];
}

void Game::render(std::uint32_t* pixels) {
    static const byte rgb[64][3] = {
#include "palette.inc"
    };
    for (unsigned i=0; i<256*240; ++i) {
        const unsigned c = ppu.GetScreen().pixels[i];
        const byte* p = rgb[c & 63];
        unsigned r=p[0], g=p[1], b=p[2];
        if (c & 64)  {r=r*3/4; b=b*3/4;}
        if (c & 128) {g=g*3/4; b=b*3/4;}
        if (c & 256) {r=r*3/4; g=g*3/4;}
        pixels[i] = 0xff000000u | (r<<16) | (g<<8) | b;
    }
}
}
