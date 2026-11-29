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

    struct Instruction
    {
        uint16_t opcode;
        uint8_t minOperands;
        uint8_t maxOperands;

        bool (*matches)(
            const std::vector<std::string>& operands
            );

        bool (*encode)(
            uint16_t baseOpcode,
            const std::vector<std::string>& operands,
            uint16_t& opcode
            );
    };

    struct SourceLine
    {
        std::string file;
        size_t number;
        std::string text;
        uint16_t address = 0;
    };

    static constexpr uint16_t programStart = 0x200;

    std::unordered_map<std::string, uint16_t> symbols;
    size_t imageSize = 0;

    static bool loadSource(
        const std::filesystem::path& inputPath,
        std::vector<SourceLine>& lines
    );

    static bool loadFile(
        const std::filesystem::path& inputPath,
        std::vector<SourceLine>& lines,
        std::vector<std::filesystem::path>& includeStack
    );

    bool firstPass(std::vector<SourceLine>& lines);

    bool defineSymbol(
        const std::string& name,
        uint16_t value,
        const SourceLine& source
    );

    bool resolveSymbols(
        std::vector<std::string>& operands,
        const SourceLine& source
    ) const;

    static bool matchLDImmediate(const std::vector<std::string>& operands);
    static bool matchLDRegister(const std::vector<std::string>& operands);
    static bool matchLDIndex(const std::vector<std::string>& operands);
    static bool matchLDReadDelayTimer(const std::vector<std::string>& operands);
    static bool matchLDLoadDelayTimer(const std::vector<std::string>& operands);
    static bool matchLDLoadIndirect(const std::vector<std::string>& operands);
    static bool matchLDStoreIndirect(const std::vector<std::string>& operands);
    static bool matchLDLoadSoundTimer(const std::vector<std::string>& operands);
    static bool matchLDKey(const std::vector<std::string>& operands);
    static bool matchLDFont(const std::vector<std::string>& operands);
    static bool matchLDBcd(const std::vector<std::string>& operands);

    static bool matchADDImmediate(const std::vector<std::string>& operands);
    static bool matchADDRegister(const std::vector<std::string>& operands);
    static bool matchADDIndex(const std::vector<std::string>& operands);

    static bool matchJPOffset(const std::vector<std::string>& operands);

    static bool matchSEImmediate(const std::vector<std::string>& operands);
    static bool matchSERegister(const std::vector<std::string>& operands);

    static bool matchSNEImmediate(const std::vector<std::string>& operands);
    static bool matchSNERegister(const std::vector<std::string>& operands);

    static bool encodeCLS(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeRET(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSYS(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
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
    static bool encodeSUBN(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSHR(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSHL(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeRND(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeDRW(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSKP(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);
    static bool encodeSKNP(uint16_t baseOpcode, const std::vector<std::string>& operands, uint16_t& opcode);

    inline static const std::unordered_map<
        std::string_view,
        std::vector<Instruction>
    > instructionTable =
    {
        { "CLS",  {
            { 0x00E0, 0, 0, nullptr, &Chip8::encodeCLS }
        } },

        { "RET",  {
            { 0x00EE, 0, 0, nullptr, &Chip8::encodeRET }
        } },

        { "SYS",  {
            { 0x0000, 1, 1, nullptr, &Chip8::encodeSYS }
        } },

        { "JP",   {
            { 0x1000, 1, 1, nullptr,                &Chip8::encodeJP },
            { 0xB000, 2, 2, &Chip8::matchJPOffset,  &Chip8::encodeJP }
        } },

        { "CALL", {
            { 0x2000, 1, 1, nullptr, &Chip8::encodeCALL }
        } },

        { "SE",   {
            { 0x3000, 2, 2, &Chip8::matchSEImmediate, &Chip8::encodeSE },
            { 0x5000, 2, 2, &Chip8::matchSERegister,  &Chip8::encodeSE }
        } },

        { "SNE",  {
            { 0x4000, 2, 2, &Chip8::matchSNEImmediate, &Chip8::encodeSNE },
            { 0x9000, 2, 2, &Chip8::matchSNERegister,  &Chip8::encodeSNE }
        } },

        { "LD",   {
            { 0x6000, 2, 2, &Chip8::matchLDImmediate,       &Chip8::encodeLD },
            { 0x8000, 2, 2, &Chip8::matchLDRegister,        &Chip8::encodeLD },
            { 0xA000, 2, 2, &Chip8::matchLDIndex,           &Chip8::encodeLD },
            { 0xF007, 2, 2, &Chip8::matchLDReadDelayTimer,  &Chip8::encodeLD },
            { 0xF015, 2, 2, &Chip8::matchLDLoadDelayTimer,  &Chip8::encodeLD },
            { 0xF018, 2, 2, &Chip8::matchLDLoadSoundTimer,  &Chip8::encodeLD },
            { 0xF00A, 2, 2, &Chip8::matchLDKey,             &Chip8::encodeLD },
            { 0xF029, 2, 2, &Chip8::matchLDFont,            &Chip8::encodeLD },
            { 0xF033, 2, 2, &Chip8::matchLDBcd,             &Chip8::encodeLD },
            { 0xF065, 2, 2, &Chip8::matchLDLoadIndirect,    &Chip8::encodeLD },
            { 0xF055, 2, 2, &Chip8::matchLDStoreIndirect,   &Chip8::encodeLD }
        } },

        { "ADD",  {
            { 0x7000, 2, 2, &Chip8::matchADDImmediate, &Chip8::encodeADD },
            { 0x8004, 2, 2, &Chip8::matchADDRegister,  &Chip8::encodeADD },
            { 0xF01E, 2, 2, &Chip8::matchADDIndex,     &Chip8::encodeADD }
        } },

        { "OR",   {
            { 0x8001, 2, 2, nullptr, &Chip8::encodeOR }
        } },

        { "AND",  {
            { 0x8002, 2, 2, nullptr, &Chip8::encodeAND }
        } },

        { "XOR",  {
            { 0x8003, 2, 2, nullptr, &Chip8::encodeXOR }
        } },

        { "SUB",  {
            { 0x8005, 2, 2, nullptr, &Chip8::encodeSUB }
        } },

        { "SUBN", {
            { 0x8007, 2, 2, nullptr, &Chip8::encodeSUBN }
        } },

        { "SHR",  {
            { 0x8006, 1, 2, nullptr, &Chip8::encodeSHR }
        } },

        { "SHL",  {
            { 0x800E, 1, 2, nullptr, &Chip8::encodeSHL }
        } },

        { "RND",  {
            { 0xC000, 2, 2, nullptr, &Chip8::encodeRND }
        } },

        { "DRW",  {
            { 0xD000, 3, 3, nullptr, &Chip8::encodeDRW }
        } },

        { "SKP",  {
            { 0xE09E, 1, 1, nullptr, &Chip8::encodeSKP }
        } },

        { "SKNP", {
            { 0xE0A1, 1, 1, nullptr, &Chip8::encodeSKNP }
        } }
    };

public:

    void initialize();

    bool assemble(
        const std::filesystem::path& inputPath,
        const std::filesystem::path& outputPath
    );
};