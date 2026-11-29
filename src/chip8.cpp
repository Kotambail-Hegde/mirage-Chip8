#include "chip8.h"
#include "logger.h"

#include <cctype>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

// STRING HELPERS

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

// Splits a trimmed operand string on ',' and trims each operand.
static void splitOperands(
    const std::string& text,
    std::vector<std::string>& operands
)
{
    if (text.empty())
        return;

    size_t start = 0;

    while (true)
    {
        const size_t delimiter = text.find(',', start);

        std::string operand = text.substr(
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

static bool isRegister(const std::string& operand)
{
    return operand.size() == 2 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'V' &&
        std::isxdigit(static_cast<unsigned char>(operand[1]));
}

static bool isIndexRegister(const std::string& operand)
{
    return operand.size() == 1 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'I';
}

static bool isDelayTimer(const std::string& operand)
{
    return operand.size() == 2 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'D' &&
        std::toupper(static_cast<unsigned char>(operand[1])) == 'T';
}

// "[I]"
static bool isMemoryIndex(const std::string& operand)
{
    return operand.size() == 3 &&
        operand[0] == '[' &&
        std::toupper(static_cast<unsigned char>(operand[1])) == 'I' &&
        operand[2] == ']';
}

static bool isSoundTimer(const std::string& operand)
{
    return operand.size() == 2 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'S' &&
        std::toupper(static_cast<unsigned char>(operand[1])) == 'T';
}

static bool isKey(const std::string& operand)
{
    return operand.size() == 1 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'K';
}

static bool isFont(const std::string& operand)
{
    return operand.size() == 1 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'F';
}

static bool isBcd(const std::string& operand)
{
    return operand.size() == 1 &&
        std::toupper(static_cast<unsigned char>(operand[0])) == 'B';
}

// Symbols and expressions are already numbers by the time matchers run
static bool isNumberLiteral(const std::string& operand)
{
    return !operand.empty() &&
        (std::isdigit(static_cast<unsigned char>(operand[0])) ||
            operand[0] == '$');
}

// OPERAND PARSING HELPERS

static bool parseRegister(const std::string& operand, uint16_t& index)
{
    if (!isRegister(operand))
        return false;

    const char c = static_cast<char>(
        std::toupper(static_cast<unsigned char>(operand[1])));

    index = static_cast<uint16_t>(c >= 'A' ? (c - 'A' + 10) : (c - '0'));
    return true;
}

// Accepts decimal, 0x.. / $.. (hex) and 0b.. (binary)
static bool parseNumber(
    const std::string& operand,
    uint16_t& value,
    uint32_t maxValue
)
{
    if (operand.empty())
        return false;

    int base = 10;
    size_t offset = 0;

    if (operand.size() > 2 && operand[0] == '0' &&
        (operand[1] == 'x' || operand[1] == 'X'))
    {
        base = 16;
        offset = 2;
    }
    else if (operand.size() > 2 && operand[0] == '0' &&
        (operand[1] == 'b' || operand[1] == 'B'))
    {
        base = 2;
        offset = 2;
    }
    else if (operand.size() > 1 && operand[0] == '$')
    {
        base = 16;
        offset = 1;
    }

    uint32_t parsed = 0;
    const char* begin = operand.data() + offset;
    const char* end = operand.data() + operand.size();

    const auto [ptr, error] = std::from_chars(begin, end, parsed, base);

    if (error != std::errc{} || ptr != end || parsed > maxValue)
        return false;

    value = static_cast<uint16_t>(parsed);
    return true;
}

// ENCODING HELPERS

class ExpressionParser
{
public:
    ExpressionParser(
        const std::string& text,
        const std::unordered_map<std::string, uint16_t>& symbols
    )
        : text(text), symbols(symbols)
    {}

    bool evaluate(int64_t& result, std::string& error)
    {
        position = 0;

        if (!parseSum(result))
        {
            error = message;
            return false;
        }

        skipSpaces();

        if (position != text.size())
        {
            error = "Unexpected '" + std::string(1, text[position]) + "'";
            return false;
        }

        return true;
    }

private:
    const std::string& text;
    const std::unordered_map<std::string, uint16_t>& symbols;
    size_t position = 0;
    std::string message;

    void skipSpaces()
    {
        while (position < text.size() &&
            (text[position] == ' ' || text[position] == '\t'))
        {
            ++position;
        }
    }

    bool parseSum(int64_t& value)
    {
        if (!parseProduct(value))
            return false;

        while (true)
        {
            skipSpaces();

            if (position >= text.size() ||
                (text[position] != '+' && text[position] != '-'))
            {
                return true;
            }

            const char op = text[position++];
            int64_t right = 0;

            if (!parseProduct(right))
                return false;

            value = (op == '+') ? value + right : value - right;
        }
    }

    bool parseProduct(int64_t& value)
    {
        if (!parseUnary(value))
            return false;

        while (true)
        {
            skipSpaces();

            if (position >= text.size() ||
                (text[position] != '*' &&
                    text[position] != '/' &&
                    text[position] != '%'))
            {
                return true;
            }

            const char op = text[position++];
            int64_t right = 0;

            if (!parseUnary(right))
                return false;

            if (op == '*')
            {
                value *= right;
            }
            else if (right == 0)
            {
                message = "Division by zero";
                return false;
            }
            else
            {
                value = (op == '/') ? value / right : value % right;
            }
        }
    }

    bool parseUnary(int64_t& value)
    {
        skipSpaces();

        if (position < text.size() &&
            (text[position] == '-' || text[position] == '+'))
        {
            const char op = text[position++];

            if (!parseUnary(value))
                return false;

            if (op == '-')
                value = -value;

            return true;
        }

        return parsePrimary(value);
    }

    bool parsePrimary(int64_t& value)
    {
        skipSpaces();

        if (position >= text.size())
        {
            message = "Unexpected end of expression";
            return false;
        }

        if (text[position] == '(')
        {
            ++position;

            if (!parseSum(value))
                return false;

            skipSpaces();

            if (position >= text.size() || text[position] != ')')
            {
                message = "Missing ')'";
                return false;
            }

            ++position;
            return true;
        }

        const size_t start = position;

        while (position < text.size() &&
            (std::isalnum(static_cast<unsigned char>(text[position])) ||
                text[position] == '_' ||
                text[position] == '$'))
        {
            ++position;
        }

        if (position == start)
        {
            message = "Unexpected '" + std::string(1, text[position]) + "'";
            return false;
        }

        const std::string token = text.substr(start, position - start);
        const unsigned char first = static_cast<unsigned char>(token[0]);

        if (std::isalpha(first) || first == '_')
        {
            const auto it = symbols.find(token);

            if (it == symbols.end())
            {
                message = "Undefined symbol '" + token + "'";
                return false;
            }

            value = it->second;
            return true;
        }

        uint16_t number = 0;

        if (!parseNumber(token, number, 0xFFFF))
        {
            message = "Invalid number '" + token + "'";
            return false;
        }

        value = number;
        return true;
    }
};

static bool evaluateExpression(
    const std::string& text,
    const std::unordered_map<std::string, uint16_t>& symbols,
    uint16_t& value,
    std::string& error
)
{
    int64_t result = 0;
    ExpressionParser parser(text, symbols);

    if (!parser.evaluate(result, error))
        return false;

    if (result < 0 || result > 0xFFFF)
    {
        error = "Value " + std::to_string(result) + " is out of range (0-65535)";
        return false;
    }

    value = static_cast<uint16_t>(result);
    return true;
}

// Vx, Vy -> base | x<<8 | y<<4
static bool encodeRegisterPair(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    uint16_t x = 0;
    uint16_t y = 0;

    if (operands.size() != 2 ||
        !parseRegister(operands[0], x) ||
        !parseRegister(operands[1], y))
    {
        return false;
    }

    opcode = static_cast<uint16_t>(baseOpcode | (x << 8) | (y << 4));
    return true;
}

// Vx, byte -> base | x<<8 | kk
static bool encodeRegisterByte(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    uint16_t x = 0;
    uint16_t kk = 0;

    if (operands.size() != 2 ||
        !parseRegister(operands[0], x) ||
        !parseNumber(operands[1], kk, 0xFF))
    {
        return false;
    }

    opcode = static_cast<uint16_t>(baseOpcode | (x << 8) | kk);
    return true;
}

// Vx -> base | x<<8
static bool encodeSingleRegister(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    uint16_t x = 0;

    if (operands.size() != 1 || !parseRegister(operands[0], x))
        return false;

    opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
    return true;
}

// nnn -> base | nnn
static bool encodeAddress(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    uint16_t nnn = 0;

    if (operands.size() != 1 || !parseNumber(operands[0], nnn, 0xFFF))
        return false;

    opcode = static_cast<uint16_t>(baseOpcode | nnn);
    return true;
}

// CORE

static bool isIdentifier(const std::string& name)
{
    if (name.empty())
        return false;

    const unsigned char first = static_cast<unsigned char>(name[0]);

    if (!std::isalpha(first) && first != '_')
        return false;

    for (const char c : name)
    {
        const unsigned char u = static_cast<unsigned char>(c);

        if (!std::isalnum(u) && u != '_')
            return false;
    }

    return true;
}

// Names that can never be labels. Expects an uppercase argument.
static bool isReservedWord(const std::string& upper)
{
    static const char* const reserved[] =
    {
        // Operand names
        "I", "V", "DT", "ST", "K", "F", "B",

        // CHIP-8 mnemonics
        "CLS", "RET", "SYS", "JP", "CALL", "SE", "SNE", "LD", "ADD",
        "OR", "AND", "XOR", "SUB", "SUBN", "SHR", "SHL", "RND", "DRW",
        "SKP", "SKNP",

        // SCHIP mnemonics
        "SCD", "SCR", "SCL", "EXIT", "LOW", "HIGH",

        // Directives
        "DB", "DW", "EQU", "ORG"
    };

    for (const char* word : reserved)
    {
        if (upper == word)
            return true;
    }

    return false;
}

static constexpr size_t maxIncludeDepth = 16;

bool Chip8::loadSource(
    const std::filesystem::path& inputPath,
    std::vector<SourceLine>& lines
)
{
    std::vector<std::filesystem::path> includeStack;
    return loadFile(inputPath, lines, includeStack);
}

bool Chip8::loadFile(
    const std::filesystem::path& inputPath,
    std::vector<SourceLine>& lines,
    std::vector<std::filesystem::path>& includeStack
)
{
    if (includeStack.size() >= maxIncludeDepth)
    {
        ERROR("Include depth limit (%zu) exceeded at: %s",
            maxIncludeDepth, inputPath.string().c_str());
        return false;
    }

    std::error_code pathError;
    std::filesystem::path key =
        std::filesystem::weakly_canonical(inputPath, pathError);

    if (pathError)
        key = inputPath;

    for (const std::filesystem::path& active : includeStack)
    {
        if (active == key)
        {
            ERROR("Circular include: %s", inputPath.string().c_str());
            return false;
        }
    }

    std::ifstream inputFile(inputPath);

    if (!inputFile.is_open())
    {
        ERROR("Failed to open input file: %s", inputPath.string().c_str());
        return false;
    }

    includeStack.push_back(key);

    const std::string fileName = inputPath.filename().string();

    std::string line;
    size_t lineNumber = 0;

    while (std::getline(inputFile, line))
    {
        ++lineNumber;

        // Remove comments
        const size_t commentPosition = line.find(';');

        if (commentPosition != std::string::npos)
            line.erase(commentPosition);

        trim(line);

        // Remove empty lines
        if (line.empty())
            continue;

        // Handle .include "file" 
        if (line.rfind(".include", 0) == 0 &&
            (line.size() == 8 || line[8] == ' ' || line[8] == '\t'))
        {
            std::string argument = line.substr(8);
            trim(argument);

            if (argument.size() < 3 ||
                argument.front() != '"' ||
                argument.back() != '"')
            {
                ERROR("%s:%zu: Expected .include \"file\"",
                    fileName.c_str(), lineNumber);
                return false;
            }

            std::filesystem::path includePath =
                argument.substr(1, argument.size() - 2);

            // Handle if relative path
            if (includePath.is_relative())
                includePath = inputPath.parent_path() / includePath;

            if (!loadFile(includePath, lines, includeStack))
                return false;

            continue;
        }

        lines.push_back({ fileName, lineNumber, line });
    }

    includeStack.pop_back();
    return true;
}

bool Chip8::defineSymbol(
    const std::string& name,
    uint16_t value,
    const SourceLine& source
)
{
    if (!isIdentifier(name))
    {
        ERROR("%s:%zu: Invalid name '%s'",
            source.file.c_str(), source.number, name.c_str());
        return false;
    }

    std::string upper = name;

    for (char& c : upper)
        c = static_cast<char>(
            std::toupper(static_cast<unsigned char>(c)));

    if (isRegister(name) ||
        isReservedWord(upper) ||
        instructionTable.find(upper) != instructionTable.end())
    {
        ERROR("%s:%zu: '%s' is a reserved name",
            source.file.c_str(), source.number, name.c_str());
        return false;
    }

    if (symbols.find(name) != symbols.end())
    {
        ERROR("%s:%zu: Duplicate symbol '%s'",
            source.file.c_str(), source.number, name.c_str());
        return false;
    }

    symbols.emplace(name, value);
    return true;
}

bool Chip8::firstPass(std::vector<SourceLine>& lines)
{
    // Need to clear this for test mode
    symbols.clear();
    imageSize = 0;

    uint32_t address = programStart;
    std::vector<bool> occupied(0x1000, false);

    std::vector<SourceLine> stripped;
    stripped.reserve(lines.size());

    for (const SourceLine& source : lines)
    {
        std::string text = source.text;

        // Handle "LABEL:"
        size_t colon = text.find(':');
        while (colon != std::string::npos)
        {
            std::string name = text.substr(0, colon);
            trim(name);

            if (address > 0xFFF)
            {
                ERROR("%s:%zu: Label '%s' is outside addressable memory",
                    source.file.c_str(), source.number, name.c_str());
                return false;
            }

            if (!defineSymbol(name, static_cast<uint16_t>(address), source))
                return false;

            text = text.substr(colon + 1);
            trim(text);

            colon = text.find(':');
        }

        // Label-only line
        if (text.empty())
            continue;

        // Handle EQU
        {
            std::stringstream probe(text);

            std::string name;
            std::string keyword;
            probe >> name >> keyword;

            if (keyword == "EQU")
            {
                std::string valueText;
                std::getline(probe, valueText);
                trim(valueText);

                uint16_t value = 0;

                std::string error;

                if (!evaluateExpression(valueText, symbols, value, error))
                {
                    ERROR("%s:%zu: Invalid EQU value '%s': %s",
                        source.file.c_str(), source.number,
                        valueText.c_str(), error.c_str());
                    return false;
                }

                if (!defineSymbol(name, value, source))
                    return false;

                continue;
            }
        }

        std::stringstream stream(text);

        std::string mnemonic;
        stream >> mnemonic;

        std::string operandText;
        std::getline(stream, operandText);
        trim(operandText);

        std::vector<std::string> operands;
        splitOperands(operandText, operands);

        if (mnemonic == "ORG")
        {
            if (text != source.text)
            {
                ERROR("%s:%zu: Labels are not allowed on an ORG line",
                    source.file.c_str(), source.number);
                return false;
            }

            if (operands.size() != 1)
            {
                ERROR("%s:%zu: ORG expects exactly one value",
                    source.file.c_str(), source.number);
                return false;
            }

            uint16_t value = 0;

            std::string error;

            if (!evaluateExpression(operands[0], symbols, value, error))
            {
                ERROR("%s:%zu: Invalid ORG value '%s': %s",
                    source.file.c_str(), source.number,
                    operands[0].c_str(), error.c_str());
                return false;
            }

            if (value < programStart || value > 0xFFF)
            {
                ERROR("%s:%zu: ORG 0x%X is outside 0x%X-0xFFF",
                    source.file.c_str(), source.number,
                    static_cast<unsigned>(value),
                    static_cast<unsigned>(programStart));
                return false;
            }

            address = value;
            continue;
        }

        uint32_t size = 2;

        if (mnemonic == "DB")
            size = static_cast<uint32_t>(operands.size());
        else if (mnemonic == "DW")
            size = static_cast<uint32_t>(operands.size() * 2);

        if (address + size > 0x1000)
        {
            ERROR("%s:%zu: Program exceeds CHIP-8 memory (0x1000)",
                source.file.c_str(), source.number);
            return false;
        }

        for (uint32_t i = 0; i < size; ++i)
        {
            if (occupied[address + i])
            {
                ERROR("%s:%zu: Overlaps previously assembled data at 0x%03X",
                    source.file.c_str(), source.number,
                    static_cast<unsigned>(address + i));
                return false;
            }

            occupied[address + i] = true;
        }

        stripped.push_back({ source.file, source.number, text,
            static_cast<uint16_t>(address) });

        address += size;

        if (address - programStart > imageSize)
            imageSize = address - programStart;
    }

    lines = std::move(stripped);
    return true;
}

// Replaces label / EQU operands with their value
bool Chip8::resolveSymbols(
    std::vector<std::string>& operands,
    const SourceLine& source
) const
{
    for (std::string& operand : operands)
    {
        if (isRegister(operand) ||
            isIndexRegister(operand) ||
            isMemoryIndex(operand))
        {
            continue;
        }

        const bool hasOperator =
            operand.find_first_of("+-*/%()") != std::string::npos;

        if (!isIdentifier(operand) && !hasOperator)
            continue;

        std::string upper = operand;

        for (char& c : upper)
            c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(c)));

        if (isReservedWord(upper))
            continue;

        uint16_t value = 0;
        std::string error;

        if (!evaluateExpression(operand, symbols, value, error))
        {
            ERROR("%s:%zu: %s",
                source.file.c_str(), source.number, error.c_str());
            return false;
        }

        operand = std::to_string(value);
    }

    return true;
}

// MATCHERS

// Vx, Vy
bool Chip8::matchRegisterRegister(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isRegister(operands[0]) &&
        isRegister(operands[1]);
}

// Vx, number
bool Chip8::matchRegisterImmediate(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isRegister(operands[0]) &&
        isNumberLiteral(operands[1]);
}

// I, number
bool Chip8::matchIndexImmediate(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isIndexRegister(operands[0]) &&
        isNumberLiteral(operands[1]);
}

// Fx07
bool Chip8::matchLDReadDelayTimer(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isRegister(operands[0]) &&
        isDelayTimer(operands[1]);
}

// Fx15
bool Chip8::matchLDLoadDelayTimer(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isDelayTimer(operands[0]) &&
        isRegister(operands[1]);
}

// LD Vx, [I]
bool Chip8::matchLDLoadIndirect(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isRegister(operands[0]) &&
        isMemoryIndex(operands[1]);
}

// LD [I], Vx
bool Chip8::matchLDStoreIndirect(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isMemoryIndex(operands[0]) &&
        isRegister(operands[1]);
}

// LD ST, Vx
bool Chip8::matchLDLoadSoundTimer(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isSoundTimer(operands[0]) &&
        isRegister(operands[1]);
}

// LD Vx, K
bool Chip8::matchLDKey(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isRegister(operands[0]) &&
        isKey(operands[1]);
}

// LD F, Vx
bool Chip8::matchLDFont(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isFont(operands[0]) &&
        isRegister(operands[1]);
}

// LD B, Vx
bool Chip8::matchLDBcd(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isBcd(operands[0]) &&
        isRegister(operands[1]);
}

// ADD I, Vx
bool Chip8::matchADDIndex(const std::vector<std::string>& operands)
{
    return operands.size() == 2 &&
        isIndexRegister(operands[0]) &&
        isRegister(operands[1]);
}

// JP V0, addr
bool Chip8::matchJPOffset(const std::vector<std::string>& operands)
{
    uint16_t x = 0;

    return operands.size() == 2 &&
        parseRegister(operands[0], x) &&
        x == 0;
}

// INSTRUCTION ENCODERS

bool Chip8::encodeCLS(
    uint16_t baseOpcode,
    const std::vector<std::string>&,
    uint16_t& opcode
)
{
    opcode = baseOpcode;
    return true;
}

bool Chip8::encodeRET(
    uint16_t baseOpcode,
    const std::vector<std::string>&,
    uint16_t& opcode
)
{
    opcode = baseOpcode;
    return true;
}

bool Chip8::encodeSYS(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SYS addr -> 0nnn
    return encodeAddress(baseOpcode, operands, opcode);
}

bool Chip8::encodeJP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // JP V0, addr -> Bnnn
    if (baseOpcode == 0xB000)
    {
        uint16_t nnn = 0;

        if (operands.size() != 2 || !parseNumber(operands[1], nnn, 0xFFF))
            return false;

        opcode = static_cast<uint16_t>(baseOpcode | nnn);
        return true;
    }

    // JP addr -> 1nnn
    return encodeAddress(baseOpcode, operands, opcode);
}

bool Chip8::encodeCALL(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // CALL addr -> 2nnn
    return encodeAddress(baseOpcode, operands, opcode);
}

bool Chip8::encodeSE(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    switch (baseOpcode)
    {
    case 0x3000: // SE Vx, byte -> 3xkk
        return encodeRegisterByte(baseOpcode, operands, opcode);

    case 0x5000: // SE Vx, Vy -> 5xy0
        return encodeRegisterPair(baseOpcode, operands, opcode);

    default:
        return false;
    }
}

bool Chip8::encodeSNE(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    switch (baseOpcode)
    {
    case 0x4000: // SNE Vx, byte -> 4xkk
        return encodeRegisterByte(baseOpcode, operands, opcode);

    case 0x9000: // SNE Vx, Vy -> 9xy0
        return encodeRegisterPair(baseOpcode, operands, opcode);

    default:
        return false;
    }
}

bool Chip8::encodeLD(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    switch (baseOpcode)
    {
    case 0x6000: // LD Vx, byte -> 6xkk
        return encodeRegisterByte(baseOpcode, operands, opcode);

    case 0x8000: // LD Vx, Vy -> 8xy0
        return encodeRegisterPair(baseOpcode, operands, opcode);

    case 0xA000: // LD I, addr -> Annn
    {
        uint16_t nnn = 0;

        if (operands.size() != 2 || !parseNumber(operands[1], nnn, 0xFFF))
            return false;

        opcode = static_cast<uint16_t>(baseOpcode | nnn);
        return true;
    }

    case 0xF007: // LD Vx, DT -> Fx07
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !parseRegister(operands[0], x) ||
            !isDelayTimer(operands[1]))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF015: // LD DT, Vx -> Fx15
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isDelayTimer(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF018: // LD ST, Vx -> Fx18
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isSoundTimer(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF00A: // LD Vx, K -> Fx0A
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !parseRegister(operands[0], x) ||
            !isKey(operands[1]))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF029: // LD F, Vx -> Fx29
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isFont(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF033: // LD B, Vx -> Fx33
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isBcd(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF065: // LD Vx, [I] -> Fx65
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !parseRegister(operands[0], x) ||
            !isMemoryIndex(operands[1]))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    case 0xF055: // LD [I], Vx -> Fx55
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isMemoryIndex(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    default:
        return false;
    }
}

bool Chip8::encodeADD(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    switch (baseOpcode)
    {
    case 0x7000: // ADD Vx, byte -> 7xkk
        return encodeRegisterByte(baseOpcode, operands, opcode);

    case 0x8004: // ADD Vx, Vy -> 8xy4
        return encodeRegisterPair(baseOpcode, operands, opcode);

    case 0xF01E: // ADD I, Vx -> Fx1E
    {
        uint16_t x = 0;

        if (operands.size() != 2 ||
            !isIndexRegister(operands[0]) ||
            !parseRegister(operands[1], x))
        {
            return false;
        }

        opcode = static_cast<uint16_t>(baseOpcode | (x << 8));
        return true;
    }

    default:
        return false;
    }
}

bool Chip8::encodeOR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // OR Vx, Vy -> 8xy1
    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeAND(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // AND Vx, Vy -> 8xy2
    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeXOR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // XOR Vx, Vy -> 8xy3
    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeSUB(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SUB Vx, Vy -> 8xy5
    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeSUBN(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SUBN Vx, Vy -> 8xy7
    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeSHR(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SHR Vx -> 8x06, SHR Vx, Vy -> 8xy6
    if (operands.size() == 1)
        return encodeSingleRegister(baseOpcode, operands, opcode);

    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeSHL(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SHL Vx -> 8x0E, SHL Vx, Vy -> 8xyE
    if (operands.size() == 1)
        return encodeSingleRegister(baseOpcode, operands, opcode);

    return encodeRegisterPair(baseOpcode, operands, opcode);
}

bool Chip8::encodeRND(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // RND Vx, byte -> Cxkk
    return encodeRegisterByte(baseOpcode, operands, opcode);
}

bool Chip8::encodeDRW(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // DRW Vx, Vy, nibble -> Dxyn
    uint16_t x = 0;
    uint16_t y = 0;
    uint16_t n = 0;

    if (operands.size() != 3 ||
        !parseRegister(operands[0], x) ||
        !parseRegister(operands[1], y) ||
        !parseNumber(operands[2], n, 0xF))
    {
        return false;
    }

    opcode = static_cast<uint16_t>(baseOpcode | (x << 8) | (y << 4) | n);
    return true;
}

bool Chip8::encodeSKP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SKP Vx -> Ex9E
    return encodeSingleRegister(baseOpcode, operands, opcode);
}

bool Chip8::encodeSKNP(
    uint16_t baseOpcode,
    const std::vector<std::string>& operands,
    uint16_t& opcode
)
{
    // SKNP Vx -> ExA1
    return encodeSingleRegister(baseOpcode, operands, opcode);
}

void Chip8::initialize()
{}

bool Chip8::assemble(
    const std::filesystem::path& inputPath,
    const std::filesystem::path& outputPath
)
{
	// Handle comments, empty lines, and includes
    std::vector<SourceLine> sourceLines;
    if (!loadSource(inputPath, sourceLines))
        return false;

    // Handle labels and constants
    if (!firstPass(sourceLines))
        return false;

    std::ofstream outputFile(outputPath, std::ios::binary);

    if (!outputFile.is_open())
    {
        ERROR("Failed to create output file: %s", outputPath.string().c_str());
        return false;
    }

    // Run the assembler
    std::vector<uint8_t> image(imageSize, 0);
    size_t position = 0;

    for (const SourceLine& source : sourceLines)
    {
        const char* file = source.file.c_str();
        const size_t lineNumber = source.number;

        position = source.address - programStart;

        // Extract mnemonic
        std::stringstream stream(source.text);

        std::string mnemonic;
        stream >> mnemonic;

        // Extract operand text
        std::string operandText;
        std::getline(stream, operandText);

        // Parse operands
        std::vector<std::string> operands;

        trim(operandText);
        splitOperands(operandText, operands);

        if (!resolveSymbols(operands, source))
            return false;

        if (mnemonic == "DB" || mnemonic == "DW")
        {
            const bool isWord = (mnemonic == "DW");

            if (operands.empty())
            {
                ERROR("%s:%zu: '%s' requires at least one value",
                    file, lineNumber, mnemonic.c_str());

                return false;
            }

            for (const std::string& operand : operands)
            {
                uint16_t value = 0;

                if (!parseNumber(operand, value, isWord ? 0xFFFF : 0xFF))
                {
                    ERROR("%s:%zu: Invalid value '%s' for '%s'",
                        file, lineNumber, operand.c_str(), mnemonic.c_str());

                    return false;
                }

                if (isWord)
                {
                    // Big-endian, same as opcodes
                    image[position++] = static_cast<uint8_t>(value >> 8);
                    image[position++] = static_cast<uint8_t>(value & 0xFF);
                }
                else
                {
                    image[position++] = static_cast<uint8_t>(value);
                }
            }

            continue;
        }

        // Instruction lookup
        const auto it = instructionTable.find(mnemonic);

        if (it == instructionTable.end())
        {
            ERROR("%s:%zu: Unknown instruction '%s'",
                file, lineNumber, mnemonic.c_str());

            return false;
        }

        const std::vector<Instruction>& instructions = it->second;

        // Select instruction format
        const Instruction* selectedInstruction = nullptr;
        bool validOperandCount = false;

        for (const Instruction& instruction : instructions)
        {
            if (operands.size() < instruction.minOperands ||
                operands.size() > instruction.maxOperands)
            {
                continue;
            }

            validOperandCount = true;

            if (instruction.matches == nullptr ||
                instruction.matches(operands))
            {
                selectedInstruction = &instruction;
                break;
            }
        }

        if (selectedInstruction == nullptr)
        {
            if (!validOperandCount)
            {
                uint8_t minOperands = instructions.front().minOperands;
                uint8_t maxOperands = instructions.front().maxOperands;

                for (const Instruction& instruction : instructions)
                {
                    if (instruction.minOperands < minOperands)
                        minOperands = instruction.minOperands;

                    if (instruction.maxOperands > maxOperands)
                        maxOperands = instruction.maxOperands;
                }

                ERROR("%s:%zu: Invalid operand count for '%s' (expected %u-%u, got %zu)",
                    file,
                    lineNumber,
                    mnemonic.c_str(),
                    minOperands,
                    maxOperands,
                    operands.size());
            }
            else
            {
                ERROR("%s:%zu: Invalid operands for '%s'",
                    file, lineNumber, mnemonic.c_str());
            }

            return false;
        }

        // Encode instruction
        uint16_t opcode = 0;

        if (!selectedInstruction->encode(
            selectedInstruction->opcode,
            operands,
            opcode))
        {
            ERROR("%s:%zu: Failed to encode '%s'",
                file, lineNumber, mnemonic.c_str());

            return false;
        }

        // Write opcode (big-endian)
        image[position++] = static_cast<uint8_t>(opcode >> 8);
        image[position++] = static_cast<uint8_t>(opcode & 0xFF);
    }

    outputFile.write(
        reinterpret_cast<const char*>(image.data()),
        static_cast<std::streamsize>(image.size())
    );

    outputFile.close();

    if (!outputFile.good())
    {
        ERROR("Failed to write output file: %s", outputPath.string().c_str());
        return false;
    }

    INFO("Created output file: %s", outputPath.string().c_str());

    return true;
}