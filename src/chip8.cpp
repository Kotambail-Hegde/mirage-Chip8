
#include "chip8.h"
#include "logger.h"

#include <fstream>
#include <sstream>
#include <utility>

// ==========================================================
// STRING HELPERS
// ==========================================================

static void trim(std::string& value)
{
    const size_t first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos)
    {
        value.clear();
        return;
    }

    const size_t last = value.find_last_not_of(" \t\r\n");

    value = value.substr(first, last - first + 1);
}

// ==========================================================
// INSTRUCTION ENCODERS
// ==========================================================

// ----------------------------------------------------------
// CLS
// ----------------------------------------------------------

bool Chip8::encodeCLS(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    opcode = baseOpcode;
    return true;
}

// ----------------------------------------------------------
// RET
// ----------------------------------------------------------

bool Chip8::encodeRET(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    opcode = baseOpcode;
    return true;
}

// ----------------------------------------------------------
// JP
// ----------------------------------------------------------

bool Chip8::encodeJP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// CALL
// ----------------------------------------------------------

bool Chip8::encodeCALL(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SE
// ----------------------------------------------------------

bool Chip8::encodeSE(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SNE
// ----------------------------------------------------------

bool Chip8::encodeSNE(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// LD
// ----------------------------------------------------------

bool Chip8::encodeLD(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// ADD
// ----------------------------------------------------------

bool Chip8::encodeADD(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// OR
// ----------------------------------------------------------

bool Chip8::encodeOR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// AND
// ----------------------------------------------------------

bool Chip8::encodeAND(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// XOR
// ----------------------------------------------------------

bool Chip8::encodeXOR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SUB
// ----------------------------------------------------------

bool Chip8::encodeSUB(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SHR
// ----------------------------------------------------------

bool Chip8::encodeSHR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SHL
// ----------------------------------------------------------

bool Chip8::encodeSHL(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// RND
// ----------------------------------------------------------

bool Chip8::encodeRND(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// DRW
// ----------------------------------------------------------

bool Chip8::encodeDRW(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SKP
// ----------------------------------------------------------

bool Chip8::encodeSKP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ----------------------------------------------------------
// SKNP
// ----------------------------------------------------------

bool Chip8::encodeSKNP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    return false;
}

// ==========================================================
// CHIP-8
// ==========================================================

void Chip8::initialize()
{}

bool Chip8::assemble(
    const std::filesystem::path& inputPath,
    const std::filesystem::path& outputPath
)
{
    // ------------------------------------------------------
    // Open input file
    // ------------------------------------------------------

    std::ifstream inputFile(inputPath);

    if (!inputFile.is_open())
    {
        ERROR("Failed to open input file: %s", inputPath.string().c_str());
        return false;
    }

    // ------------------------------------------------------
    // Create output file
    // ------------------------------------------------------

    std::ofstream outputFile(outputPath, std::ios::binary);

    if (!outputFile.is_open())
    {
        ERROR("Failed to create output file: %s", outputPath.string().c_str());
        return false;
    }

    // ------------------------------------------------------
    // Parse source
    // ------------------------------------------------------

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(inputFile, line))
    {
        ++lineNumber;

        // Remove comments
        const size_t commentPosition = line.find(';');

        if (commentPosition != std::string::npos)
            line.erase(commentPosition);

        // Skip empty lines
        if (line.find_first_not_of(" \t\r\n") == std::string::npos)
            continue;

        // Extract mnemonic
        std::stringstream stream(line);

        std::string mnemonic;
        stream >> mnemonic;

        // Extract operand text
        std::string operandText;
        std::getline(stream, operandText);

        // --------------------------------------------------
        // Instruction lookup
        // --------------------------------------------------

        const auto it = instructionTable.find(mnemonic);

        if (it == instructionTable.end())
        {
            ERROR("Line %zu: Unknown instruction '%s'",
                lineNumber, mnemonic.c_str());

            return false;
        }

        const Instruction& instruction = it->second;

        // --------------------------------------------------
        // Parse operands
        // --------------------------------------------------

        std::vector<std::string> operands;

        trim(operandText);

        if (!operandText.empty())
        {
            size_t start = 0;

            while (true)
            {
                const size_t delimiter = operandText.find(',', start);

                std::string operand = operandText.substr(
                    start,
                    delimiter == std::string::npos
                    ? std::string::npos
                    : delimiter - start
                );

                trim(operand);
                operands.push_back(std::move(operand));

                if (delimiter == std::string::npos)
                    break;

                start = delimiter + 1;
            }
        }

        // --------------------------------------------------
        // Validate operand count
        // --------------------------------------------------

        if (operands.size() < instruction.minOperands ||
            operands.size() > instruction.maxOperands)
        {
            ERROR("Line %zu: Invalid operand count for '%s' (expected %u-%u, got %zu)",
                lineNumber,
                mnemonic.c_str(),
                instruction.minOperands,
                instruction.maxOperands,
                operands.size());

            return false;
        }

        // --------------------------------------------------
        // Encode instruction
        // --------------------------------------------------

        uint16_t opcode = 0;

        if (!instruction.encode(instruction.opcode, operands, opcode))
        {
            ERROR("Line %zu: Failed to encode '%s'",
                lineNumber, mnemonic.c_str());

            return false;
        }

        // --------------------------------------------------
        // Write opcode (big-endian)
        // --------------------------------------------------

        const uint8_t bytes[2] =
        {
            static_cast<uint8_t>(opcode >> 8),
            static_cast<uint8_t>(opcode & 0xFF)
        };

        outputFile.write(
            reinterpret_cast<const char*>(bytes),
            sizeof(bytes)
        );

        if (!outputFile.good())
        {
            ERROR("Line %zu: Failed to write output.", lineNumber);
            return false;
        }
    }

    // ------------------------------------------------------
    // Close files
    // ------------------------------------------------------

    inputFile.close();
    outputFile.close();

    if (!outputFile.good())
    {
        ERROR("Failed to write output file: %s", outputPath.string().c_str());
        return false;
    }

    INFO("Created output file: %s", outputPath.string().c_str());

    return true;
}
