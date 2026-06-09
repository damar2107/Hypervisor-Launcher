#pragma once
#include <cstdint>

namespace j4va {
constexpr uint32_t F_MODRM       = 0x1;
constexpr uint32_t F_SIB         = 0x2;
constexpr uint32_t F_IMM8        = 0x4;
constexpr uint32_t F_IMM16       = 0x8;
constexpr uint32_t F_IMM32       = 0x10;
constexpr uint32_t F_IMM64       = 0x20;
constexpr uint32_t F_DISP8       = 0x40;
constexpr uint32_t F_DISP16      = 0x80;
constexpr uint32_t F_DISP32      = 0x100;
constexpr uint32_t F_RELATIVE    = 0x200;
constexpr uint32_t F_ERROR       = 0x1000;
constexpr uint32_t F_PREFIX_REX  = 0x40000000;

#pragma pack(push, 1)
struct hde64s {
    uint8_t len, p_rep, p_lock, p_seg, p_66, p_67;
    uint8_t rex, rex_w, rex_r, rex_x, rex_b;
    uint8_t opcode, opcode2;
    uint8_t modrm, modrm_mod, modrm_reg, modrm_rm;
    uint8_t sib, sib_scale, sib_index, sib_base;
    union { uint8_t imm8; uint16_t imm16; uint32_t imm32; uint64_t imm64; } imm;
    union { uint8_t disp8; uint16_t disp16; uint32_t disp32; } disp;
    uint32_t flags;
};
#pragma pack(pop)
unsigned int hde64_disasm(const void* code, hde64s* hs);

} // namespace j4va
