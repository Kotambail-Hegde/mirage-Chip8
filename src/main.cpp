#include "chip8.h"
#include "logger.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

static bool readBinaryFile(
    const std::filesystem::path& path,
    std::vector<uint8_t>& data
)
{
    std::ifstream file(path, std::ios::binary);

    if (!file.is_open())
        return false;

    data.assign(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );

    return !file.bad();
}

static bool compareWithReference(
    const std::filesystem::path& outputPath,
    const std::filesystem::path& referencePath
)
{
    if (!std::filesystem::exists(referencePath))
    {
        ERROR("Reference binary not found: %s",
            referencePath.string().c_str());
        return false;
    }

    std::vector<uint8_t> actual;
    std::vector<uint8_t> expected;

    if (!readBinaryFile(outputPath, actual))
    {
        ERROR("Failed to read output binary: %s",
            outputPath.string().c_str());
        return false;
    }

    if (!readBinaryFile(referencePath, expected))
    {
        ERROR("Failed to read reference binary: %s",
            referencePath.string().c_str());
        return false;
    }

    const size_t common = std::min(actual.size(), expected.size());

    for (size_t i = 0; i < common; ++i)
    {
        if (actual[i] != expected[i])
        {
            ERROR("Mismatch at offset 0x%04zX: expected %02X, got %02X",
                i,
                static_cast<unsigned>(expected[i]),
                static_cast<unsigned>(actual[i]));
            return false;
        }
    }

    if (actual.size() != expected.size())
    {
        ERROR("Size mismatch: expected %zu bytes, got %zu bytes",
            expected.size(), actual.size());
        return false;
    }

    return true;
}

static void parseLogOptions(int& argc, char* argv[])
{
    int kept = 1;

    for (int i = 1; i < argc; ++i)
    {
        const std::string argument = argv[i];

        if (argument == "-q")
            logLevel = LOG_LEVEL_QUIET;
        else if (argument == "-v")
            logLevel = LOG_LEVEL_VERBOSE;
        else if (argument == "-vv")
            logLevel = LOG_LEVEL_DEBUG;
        else
            argv[kept++] = argv[i];
    }

    argc = kept;
}

static void printUsage()
{
    std::printf("Usage:\n");
    std::printf("  mc8 [-q | -v | -vv] <input.asm> [-o output.ch8]\n");
    std::printf("  mc8 [-q | -v | -vv] -test [all | test_number]\n");
    std::printf("  mc8 --version\n");
    std::printf("  mc8 -clean\n");
}

int main(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string argument = argv[i];

        if (argument == "--version" || argument == "-V")
        {
            std::printf("%.4f\n", Chip8::version());
            return 0;
        }
    }

    parseLogOptions(argc, argv);

    if (argc < 2 || argc > 4)
    {
        printUsage();
        return 1;
    }

    Chip8 chip8;
    chip8.initialize();

    if (std::string(argv[1]) == "-clean")
    {
        if (argc > 2)
        {
            ERROR("Too many arguments for -clean.");
            return 1;
        }

        const std::filesystem::path testDirectory = MC8_TEST_DIRECTORY;

        std::vector<std::filesystem::path> outputs;
        std::error_code error;

        for (const auto& entry :
            std::filesystem::recursive_directory_iterator(testDirectory, error))
        {
            if (entry.is_regular_file() &&
                entry.path().extension() == ".ch8")
            {
                outputs.push_back(entry.path());
            }
        }

        size_t removed = 0;

        for (const auto& path : outputs)
        {
            if (std::filesystem::remove(path, error))
                ++removed;
        }

        INFO("Removed %zu .ch8 file(s)", removed);
        return 0;
    }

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

            std::filesystem::path referencePath = inputPath;
            referencePath.replace_extension(".ref");

            INFO("[%zu/%zu] %s",
                i + 1,
                testFiles.size(),
                inputPath.filename().string().c_str());

            // Remove stale output so a failed assemble can never
            // be compared against a binary from a previous run.
            std::error_code removeError;
            std::filesystem::remove(outputPath, removeError);

            bool expectFail = false;

            for (const auto& part : inputPath.parent_path())
            {
                if (part == "expected_fail")
                    expectFail = true;
            }

            const bool assembled = chip8.assemble(inputPath, outputPath);

            const bool ok = expectFail
                ? !assembled
                : assembled && compareWithReference(outputPath, referencePath);

            if (ok)
            {
                if (expectFail)
                    EVENT("PASS (failed as expected)");
                else
                    EVENT("PASS");

                ++passed;
            }
            else
            {
                if (expectFail)
                    ERROR("Expected assembly to fail, but it succeeded");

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