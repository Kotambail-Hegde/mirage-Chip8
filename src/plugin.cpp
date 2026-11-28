
#include <cstdint>

#ifdef _WIN32
#define MIRAGE_PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define MIRAGE_PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif

// ---------------------------------------------------------------------------
// Plugin information
// ---------------------------------------------------------------------------

MIRAGE_PLUGIN_EXPORT const char* mirage_plugin_name()
{
    return "CHIP-8";
}

MIRAGE_PLUGIN_EXPORT std::uint32_t mirage_plugin_version()
{
    return 1;
}
