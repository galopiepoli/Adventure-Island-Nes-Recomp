// Included inside Nes::Core. PAL bus timings follow NstCpu.cpp (GPL-2.0+).
// Values and branch destinations come from the C++ compiler as literals.
inline void Cpu::aiStart(uint instruction, uint next) {
    cycles.offset = cycles.count;
    interrupt.pollLimit = CYCLE_MAX;
    opcode = busData = busDataInternal = instruction;
    pc = next;
}

inline void Cpu::aiCall(uint target) {
    const uint ret = pc-1;
    cycles.count += cycles.clock[2];
    Push8(ret >> 8);
    cycles.count += cycles.clock[0];
    Push8(ret & 255);
    cycles.count += cycles.clock[0];
    busData = busDataInternal = target >> 8;
    pc = target;
    cycles.count += cycles.clock[0];
}

inline void Cpu::aiBranch(bool take, uint dest) {
    cycles.count += cycles.clock[1];
    if (!take) return;
    const uint provisional = (pc & 0xff00) | (dest & 255);
    PeekBus(provisional);
    if (provisional != dest) {
        cycles.count += cycles.clock[0];
        PeekBus(provisional);
    } else interrupt.pollLimit = cycles.offset + cycles.clock[1];
    pc = dest;
    cycles.count += cycles.clock[0];
}

inline uint Cpu::aiRead(uint dst) {
    uint data = PeekBus(dst);
    cycles.count += cycles.clock[0];
    return data;
}
inline uint Cpu::aiAbs(uint v, bool) {
    cycles.count += cycles.clock[2];
    busData = busDataInternal = v >> 8;
    return v;
}
inline uint Cpu::aiIndexed(uint v, uint index, bool write) {
    const uint dst = v + index;
    if (write || ((dst ^ v) & 0x100)) {
        PeekBus((v & 0xff00) | (dst & 255));
        cycles.count += cycles.clock[0];
    }
    return dst;
}
inline uint Cpu::aiAbsX(uint v, bool write) {
    return aiIndexed(aiAbs(v,write), x, write);
}
inline uint Cpu::aiAbsY(uint v, bool write) {
    return aiIndexed(aiAbs(v,write), y, write);
}
inline uint Cpu::aiIndX(uint v, bool) {
    cycles.count += cycles.clock[4];
    return FetchZpg16(v+x);
}
inline uint Cpu::aiIndY(uint v, bool write) {
    cycles.count += cycles.clock[3];
    return aiIndexed(FetchZpg16(v), y, write);
}
#include "instructions.inc"
