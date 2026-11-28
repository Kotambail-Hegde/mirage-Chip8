
#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

class Chip8
{
private:

    // ==========================================================
    // INSTRUCTION DEFINITION
    // ==========================================================

    struct Instruction
    {
        uint16_t opcode;
        uint8_t minOperands;
        uint8_t maxOperands;

        bool (*encode)(
            uint16_t baseOpcode,
            const std::vector<std::string>& operands,
            uint16_t& opcode
            );
    };

    // ==========================================================
    // INSTRUCTION ENCODERS
    // ==========================================================

    static bool encodeCLS(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeRET(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeJP(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeCALL(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSE(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSNE(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeLD(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeADD(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeOR(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeAND(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeXOR(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSUB(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSHR(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSHL(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeRND(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeDRW(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSKP(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSKNP(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);

    // ==========================================================
    // INSTRUCTION LOOKUP TABLE
    // ==========================================================

    inline static const std::unordered_map<std::string_view, Instruction> instructionTable =
    {
        { "CLS",  { 0x00E0, 0, 0, &Chip8::encodeCLS  } },
        { "RET",  { 0x00EE, 0, 0, &Chip8::encodeRET  } },
        { "JP",   { 0x1000, 1, 1, &Chip8::encodeJP   } },
        { "CALL", { 0x2000, 1, 1, &Chip8::encodeCALL } },
        { "SE",   { 0x3000, 2, 2, &Chip8::encodeSE   } },
        { "SNE",  { 0x4000, 2, 2, &Chip8::encodeSNE  } },
        { "LD",   { 0x6000, 2, 2, &Chip8::encodeLD   } },
        { "ADD",  { 0x7000, 2, 2, &Chip8::encodeADD  } },
        { "OR",   { 0x8001, 2, 2, &Chip8::encodeOR   } },
        { "AND",  { 0x8002, 2, 2, &Chip8::encodeAND  } },
        { "XOR",  { 0x8003, 2, 2, &Chip8::encodeXOR  } },
        { "SUB",  { 0x8005, 2, 2, &Chip8::encodeSUB  } },
        { "SHR",  { 0x8006, 1, 2, &Chip8::encodeSHR  } },
        { "SHL",  { 0x800E, 1, 2, &Chip8::encodeSHL  } },
        { "RND",  { 0xC000, 2, 2, &Chip8::encodeRND  } },
        { "DRW",  { 0xD000, 3, 3, &Chip8::encodeDRW  } },
        { "SKP",  { 0xE09E, 1, 1, &Chip8::encodeSKP  } },
        { "SKNP", { 0xE0A1, 1, 1, &Chip8::encodeSKNP } }
    };

public:

    void initialize();

    bool assemble(
        const std::filesystem::path& inputPath,
        const std::filesystem::path& outputPath
    );
};
