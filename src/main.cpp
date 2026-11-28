
#include "chip8.h"
#include "logger.h"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 4)
    {
        WARN("Usage:");
        WARN("  mc8 <input.asm> [-o output.ch8]");
        WARN("  mc8 -test [all | test_number]");
        return 1;
    }

    Chip8 chip8;
    chip8.initialize();

    // ==========================================================
    // ASSEMBLER TESTS
    // ==========================================================

    if (std::string(argv[1]) == "-test")
    {
        if (argc > 3)
        {
            ERROR("Too many arguments for -test.");
            return 1;
        }

        const std::filesystem::path testDirectory = MC8_TEST_DIRECTORY;

        if (!std::filesystem::exists(testDirectory) ||
            !std::filesystem::is_directory(testDirectory))
        {
            ERROR("Test directory not found: %s",
                testDirectory.string().c_str());
            return 1;
        }

        std::vector<std::filesystem::path> testFiles;

        for (const auto& entry :
            std::filesystem::recursive_directory_iterator(testDirectory))
        {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".asm")
            {
                testFiles.push_back(entry.path());
            }
        }

        std::sort(testFiles.begin(), testFiles.end());

        if (testFiles.empty())
        {
            WARN("No assembler tests found.");
            return 1;
        }

        size_t firstTest = 0;
        size_t lastTest = testFiles.size();

        if (argc == 3 && std::string(argv[2]) != "all")
        {
            size_t testNumber = 0;
            const std::string argument = argv[2];

            const auto [ptr, error] = std::from_chars(
                argument.data(),
                argument.data() + argument.size(),
                testNumber
            );

            if (error != std::errc{} ||
                ptr != argument.data() + argument.size() ||
                testNumber == 0 ||
                testNumber > testFiles.size())
            {
                ERROR("Invalid test number: %s", argv[2]);
                ERROR("Valid range: 1-%zu", testFiles.size());
                return 1;
            }

            firstTest = testNumber - 1;
            lastTest = testNumber;
        }

        INFO("Assembler tests: %zu", testFiles.size());

        size_t passed = 0;
        size_t failed = 0;

        for (size_t i = firstTest; i < lastTest; ++i)
        {
            const auto& inputPath = testFiles[i];

            std::filesystem::path outputPath = inputPath;
            outputPath.replace_extension(".ch8");

            INFO("[%zu/%zu] %s",
                i + 1,
                testFiles.size(),
                inputPath.filename().string().c_str());

            if (chip8.assemble(inputPath, outputPath))
            {
                EVENT("PASS");
                ++passed;
            }
            else
            {
                ERROR("FAIL");
                ++failed;
            }
        }

        INFO("----------------------------------------");
        INFO("Test results:");
        EVENT("Passed: %zu", passed);

        if (failed > 0)
            ERROR("Failed: %zu", failed);
        else
            INFO("Failed: %zu", failed);

        INFO("Total:  %zu", passed + failed);
        INFO("----------------------------------------");

        return failed == 0 ? 0 : 1;
    }

    // ==========================================================
    // SINGLE FILE ASSEMBLY
    // ==========================================================

    if (argc > 4)
    {
        WARN("Usage: mc8 <input.asm> [-o output.ch8]");
        return 1;
    }

    const std::filesystem::path inputPath = argv[1];

    if (inputPath.extension() != ".asm")
    {
        ERROR("Input file must have an .asm extension.");
        return 1;
    }

    std::filesystem::path outputPath;

    if (argc == 4)
    {
        if (std::string(argv[2]) != "-o")
        {
            ERROR("Unknown argument: %s", argv[2]);
            return 1;
        }

        outputPath = argv[3];
    }
    else if (argc == 3)
    {
        ERROR("Expected output path after -o.");
        return 1;
    }
    else
    {
        outputPath = inputPath;
        outputPath.replace_extension(".ch8");
    }

    if (outputPath.extension() != ".ch8")
    {
        ERROR("Output file must have a .ch8 extension.");
        return 1;
    }

    INFO("Input:  %s", inputPath.string().c_str());
    INFO("Output: %s", outputPath.string().c_str());

    INFO("Starting assembly...");

    if (!chip8.assemble(inputPath, outputPath))
    {
        ERROR("Assembly failed.");
        return 1;
    }

    EVENT("Assembly completed successfully.");

    return 0;
}
