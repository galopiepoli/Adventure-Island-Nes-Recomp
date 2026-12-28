#pragma once
#include "NstCpu.hpp"
#include "NstPpu.hpp"
#include <cstdint>
#include <string>
#include <array>

namespace Nes::Core {
class Game {
    NES_DECL_PEEK(Program);
    NES_DECL_POKE(Bank);
    NES_DECL_PEEK(Pad);
    NES_DECL_POKE(Latch);
    NES_DECL_POKE(FrameControl);
    std::array<byte,32768> program{}, graphics{};
    unsigned buttons = 0, shift = 0, strobe = 0;
public:
    enum Key { Jump=1, Run=2, Select=4, Start=8, Up=16, Down=32, Left=64, Right=128 };
    static constexpr double fps = double(CLK_PAL) / CLK_PAL_DIV / PPU_RP2C07_HVSYNC;
    static constexpr unsigned rate = 48000;
    Cpu cpu;
    Ppu ppu;
    std::int16_t audio[1200]{};
    unsigned count = 0;
    explicit Game(const std::string& romPath);
    void step(unsigned input);
    void render(std::uint32_t* pixels);
};
}
