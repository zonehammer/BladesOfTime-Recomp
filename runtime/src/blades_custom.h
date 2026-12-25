#pragma once
#include <cstdint>
#include <filesystem>

namespace blades::custom
{
    // The game opens one of its files: true if parts of it are to be replaced as it is read.
    bool Opened(const std::filesystem::path& host, const std::filesystem::path& folder);
    // What was just read of that file: n bytes from `at`.
    void Read(uint64_t at, uint8_t* to, size_t n);
}
