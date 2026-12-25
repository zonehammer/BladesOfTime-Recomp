// The colours and paint made in the launcher (Customise): the textures it has ready in
// game\hdd\customise\game take the place of the game's own as the game reads its pack. Each is
// exactly as long as the one it replaces, so nothing else changes, and the disc's file is
// never touched. launcher\wardrobe.h (Bake) makes them and says what is in one.
#include "game.h"
#if GAME_BLADES
#include "blades_custom.h"
#include "log.h"
#include "options.h"

#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <vector>

namespace blades::custom
{
    namespace
    {
        struct Piece
        {
            uint64_t at;
            std::vector<uint8_t> bytes;
        };
        std::vector<Piece> s_pieces;   // set once, before the first read
        uint32_t Get32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }

        void Load(const std::filesystem::path& pack, const std::filesystem::path& folder)
        {
            namespace fs = std::filesystem;
            std::error_code ec;
            std::ifstream in(pack, std::ios::binary);
            for (const auto& entry : fs::directory_iterator(folder, ec))
            {
                if (entry.path().extension() != ".tex")
                    continue;
                std::ifstream f(entry.path(), std::ios::binary);
                std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                const std::string name = entry.path().stem().string();
                if (b.size() < 20 || std::memcmp(b.data(), "BTTEX1\0\0", 8) || Get32(&b[12]) != b.size() - 20)
                {
                    Log("Customise: %s isn't whole, left out", name.c_str());
                    continue;
                }
                Piece p{ Get32(&b[8]), std::vector<uint8_t>(b.begin() + 20, b.end()) };
                std::vector<uint8_t> there(p.bytes.size());
                in.clear();
                in.seekg(std::streamoff(p.at));
                in.read(reinterpret_cast<char*>(there.data()), std::streamsize(there.size()));
                uint32_t sum = 2166136261u;
                for (uint8_t v : there)
                    sum = (sum ^ v) * 16777619u;
                if (size_t(in.gcount()) != there.size() || sum != Get32(&b[16]))
                {
                    Log("Customise: %s was made for another copy of the game, left out", name.c_str());
                    continue;
                }
                Log("Customise: %s has your colours", name.c_str());
                s_pieces.push_back(std::move(p));
            }
        }
    }

    bool Opened(const std::filesystem::path& host, const std::filesystem::path& folder)
    {
        if (host.filename() != "xb2.gameres.dxp.bin")
            return false;
        static std::once_flag s_once;
        std::call_once(s_once, [&] {
            if (options::OwnColours())
                Load(host, folder);
            Log("Customise: %zu textures are yours%s", s_pieces.size(), options::OwnColours() ? "" : " (Use my colours is off)");
        });
        return !s_pieces.empty();
    }

    void Read(uint64_t at, uint8_t* to, size_t n)
    {
        for (const Piece& p : s_pieces)
        {
            const uint64_t from = std::max(at, p.at), end = std::min<uint64_t>(at + n, p.at + p.bytes.size());
            if (from < end)
                std::memcpy(to + (from - at), p.bytes.data() + (from - p.at), size_t(end - from));
        }
    }
}
#endif
