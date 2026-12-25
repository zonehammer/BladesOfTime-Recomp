#pragma once
#include <cstdint>
#include <filesystem>
#include <vector>

namespace blades::data
{
    // The file to open in place of one of the game's: itself, or a changed copy in the cache folder.
    // A texture of the game's texture pack (res/texpack/xb2.tex.dxp.bin) as the GPU has it in
    // memory: size bytes. False when it isn't there.
    bool PackedTexture(const char* name, std::vector<uint8_t>& out, size_t size);
    std::filesystem::path Opened(const std::filesystem::path& host, const std::filesystem::path& cache);
}
