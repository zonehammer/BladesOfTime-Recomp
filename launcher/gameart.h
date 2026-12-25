// The game's own menu artwork and lettering, for the launcher (menu_ui.h) and the F1 menu
// (xenia_bridge.cpp): read from the player's own extracted disc each time, never shipped.
// Without the files (before Setup, in the GitHub builds) both draw plain shapes instead.
//
// game/extracted/ui: menu.ddsx (slider, arrows, strips), select.ddsx (the chosen item's strip
// and emblem), logo.ddsx, fonts.1080.bin (the letters). A .ddsx is a 32-byte header, then the
// texture as the console has it (tiled, big-endian), as it is or as a zlib stream.
#pragma once

#include "deflate.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace blades::gameart
{
    using Bytes = std::vector<uint8_t>;
    struct Sheet
    {
        int w = 0, h = 0;
        Bytes rgba;
    };
    // The game's letters, plain ASCII. x, y, w, h: in the letters' picture; left, top: from the
    // pen, which stands on the line; step: to the next letter.
    struct Glyph { int x = 0, y = 0, w = 0, h = 0, left = 0, top = 0, step = 0; bool there = false; };
    struct Face
    {
        std::string name;
        float em = 0;   // the size it was drawn at
        std::array<Glyph, 128> glyph{};
    };
    struct Art
    {
        Sheet menu, select, logo, letters;   // letters: white, the shape in alpha
        std::vector<Face> faces;             // smallest first
        bool Pictures() const { return menu.w && select.w && logo.w; }
        // The face to draw letters `px` high with: the nearest that isn't much smaller.
        const Face* For(float px) const
        {
            for (const Face& f : faces)
                if (f.em >= px * 0.85f)
                    return &f;
            return faces.empty() ? nullptr : &faces.back();
        }
    };

    // Pieces of menu.ddsx (its sizes are from the game's ui/menu.blk).
    struct Piece { float x, y, w, h; };
    inline constexpr Piece kMiddle{ 317, 0, 379, 41 }, kSlider{ 698, 34, 254, 26 }, kStar{ 796, 0, 50, 26 }, kArrowL{ 848, 0, 32, 23 }, kArrowR{ 926, 0, 32, 23 };
    // select.ddsx: 512 x 64. The strip starts at 60 and dies in by 200; the emblem is 262 to 442, its
    // middle at 318; the gold lines are 33 apart round the middle.
    inline constexpr float kStripFrom = 56, kEmblemFrom = 262, kEmblemMid = 318, kEmblemTo = 442, kStripTo = 508, kStripLines = 33;

    inline uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
    inline uint32_t Be16(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }
    inline Bytes ReadFile(const std::filesystem::path& path)
    {
        std::ifstream f(path, std::ios::binary);
        return Bytes(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
    // Where the console keeps texel or block x, y of a picture `wide` across; log: its size's power of 2.
    inline size_t Place(uint32_t x, uint32_t y, uint32_t wide, uint32_t log)
    {
        wide = (wide + 31) & ~31u;
        const uint32_t macro = ((x >> 5) + (y >> 5) * (wide >> 5)) << (log + 7), micro = ((x & 7) + ((y & 6) << 2)) << log,
                       at = macro + ((micro & ~15u) << 1) + (micro & 15) + ((y & 8) << (3 + log)) + ((y & 1) << 4);
        return ((at & ~0x1FFu) << 3) + ((at & 0x1C0) << 2) + (at & 0x3F) + ((y & 16) << 7) + (((((y & 8) >> 2) + (x >> 3)) & 3) << 6);
    }

    inline bool ReadSheet(const std::filesystem::path& path, Sheet& s)
    {
        const Bytes file = ReadFile(path);
        if (file.size() < 64 || std::memcmp(file.data(), "DDSx", 4))
            return false;
        const uint32_t w = Be16(&file[12]), h = Be16(&file[14]), packed = Be32(&file[28]);
        if (!w || !h || w > 4096 || h > 4096)
            return false;
        Bytes data;
        if (file[8] & 0x80)
        {
            if (packed > file.size() - 32 || !zip::Inflate(&file[file.size() - packed], packed, data, 32u << 20))
                return false;
        }
        else   // some start with how long they are
            data.assign(file.begin() + (Be32(&file[32]) == file.size() - 40 ? 40 : 32), file.end());
        Bytes out(size_t(w) * h * 4);
        if (file[4] == 0x18)   // A8R8G8B8
        {
            for (uint32_t y = 0; y < h; y++)
                for (uint32_t x = 0; x < w; x++)
                    if (const size_t at = Place(x, y, w, 2); at + 4 <= data.size())
                    {
                        uint8_t* p = &out[(size_t(y) * w + x) * 4];
                        p[0] = data[at + 1], p[1] = data[at + 2], p[2] = data[at + 3], p[3] = data[at];
                    }
        }
        else if (file[4] == 0x1A && file[7] == 0x54)   // DXT5, its 16-bit words turned round
        {
            for (uint32_t by = 0; by < h / 4; by++)
                for (uint32_t bx = 0; bx < w / 4; bx++)
                {
                    const size_t at = Place(bx, by, w / 4, 4);
                    if (at + 16 > data.size())
                        continue;
                    uint8_t b[16];
                    for (int i = 0; i < 16; i++)
                        b[i] = data[at + size_t(i ^ 1)];
                    int alpha[8] = { b[0], b[1] };
                    for (int i = 2; i < 8; i++)
                        alpha[i] = b[0] > b[1] ? ((8 - i) * b[0] + (i - 1) * b[1]) / 7 : i < 6 ? ((6 - i) * b[0] + (i - 1) * b[1]) / 5 : i == 6 ? 0 : 255;
                    uint64_t which = 0;
                    for (int i = 0; i < 6; i++)
                        which |= uint64_t(b[2 + i]) << (8 * i);
                    int col[4][3];
                    for (int i = 0; i < 2; i++)
                    {
                        const int c = b[8 + i * 2] | b[9 + i * 2] << 8;
                        col[i][0] = (c >> 11) * 255 / 31, col[i][1] = (c >> 5 & 63) * 255 / 63, col[i][2] = (c & 31) * 255 / 31;
                    }
                    for (int k = 0; k < 3; k++)
                        col[2][k] = (2 * col[0][k] + col[1][k]) / 3, col[3][k] = (col[0][k] + 2 * col[1][k]) / 3;
                    const uint32_t pick = uint32_t(b[12]) | uint32_t(b[13]) << 8 | uint32_t(b[14]) << 16 | uint32_t(b[15]) << 24;
                    for (uint32_t i = 0; i < 16; i++)
                    {
                        uint8_t* p = &out[((size_t(by) * 4 + i / 4) * w + bx * 4 + i % 4) * 4];
                        const int* c = col[pick >> (2 * i) & 3];
                        p[0] = uint8_t(c[0]), p[1] = uint8_t(c[1]), p[2] = uint8_t(c[2]), p[3] = uint8_t(alpha[which >> (3 * i) & 7]);
                    }
                }
        }
        else
            return false;
        s.w = int(w), s.h = int(h), s.rgba = std::move(out);
        return true;
    }

    // "DFB" and how many faces, each: its length, then where its letters are (24 bytes each: the
    // corners in the picture as parts of its size, those round the pen in pixels, the step, the
    // picture's number), a table from characters to letters, its name. Then the picture, 8 bits a pixel.
    inline bool ReadLetters(const std::filesystem::path& path, Art& art)
    {
        const Bytes file = ReadFile(path);
        if (file.size() < 4096 || std::memcmp(file.data(), "DFB", 3))
            return false;
        const uint8_t mark[4] = { 'D', 'D', 'S', 'x' };
        const size_t pic = size_t(std::search(file.begin() + 8, file.end(), mark, mark + 4) - file.begin());
        if (pic + 64 > file.size() || !(file[pic + 8] & 0x80))
            return false;
        const int w = int(Be16(&file[pic + 12])), h = int(Be16(&file[pic + 14]));
        const size_t packed = Be32(&file[pic + 28]);
        Bytes data;
        if (w < 64 || h < 64 || w > 4096 || h > 8192 || pic + 32 + packed > file.size() || !zip::Inflate(&file[pic + 32], packed, data, 64u << 20))
            return false;
        auto number = [](const uint8_t* p) {
            const uint32_t v = Be32(p);
            float f;
            std::memcpy(&f, &v, 4);
            return f;
        };
        std::vector<Face> faces;
        size_t at = 8;
        for (uint32_t n = Be32(&file[4]); n && n < 32 && at + 4 < pic; n--)
        {
            const size_t size = Be32(&file[at]);
            const uint8_t* b = &file[at + 4];
            if (size < 0x240 || at + 4 + size > pic)
                return false;
            const size_t glyphs = Be32(b), count = Be32(b + 4), name = Be32(b + 0x220);
            if (count > 4096 || glyphs + count * 24 > size || name >= size)
                return false;
            Face face;
            face.name.assign(reinterpret_cast<const char*>(b + name), strnlen(reinterpret_cast<const char*>(b + name), size - name));
            const int left = int16_t(Be16(b + 28)), top = int16_t(Be16(b + 30));
            for (int c = 32; c < 127; c++)
            {
                const size_t i = Be16(b + 0x20 + c * 2);
                if (i >= count)
                    continue;
                const uint8_t* g = b + glyphs + i * 24;
                Glyph& to = face.glyph[size_t(c)];
                to.step = int16_t(Be16(g + 20));
                to.there = to.step > 0 && (c == ' ' || Be16(g + 22) == 0);
                if (!to.there || Be16(g + 22) != 0)
                    continue;
                to.x = int(std::lround(number(g) * float(w))), to.y = int(std::lround(number(g + 4) * float(h)));
                to.w = int(std::lround(number(g + 8) * float(w))) - to.x, to.h = int(std::lround(number(g + 12) * float(h))) - to.y;
                to.left = int8_t(g[16]) + left, to.top = int8_t(g[17]) + top;
                if (to.w < 0 || to.h < 0 || to.x < 0 || to.y < 0 || to.x + to.w > w || to.y + to.h > h)
                    to = {};
            }
            face.em = float(face.glyph['H'].h) / 0.68f;   // the capitals of a Bookman
            if ((face.name == "small" || face.name == "system" || face.name == "title" || face.name == "title_big") && face.em > 8 && face.glyph['e'].there)
                faces.push_back(std::move(face));
            at += 4 + size;
        }
        if (faces.empty())
            return false;
        std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) { return a.em < b.em; });
        art.letters.w = w, art.letters.h = h;
        art.letters.rgba.assign(size_t(w) * size_t(h) * 4, 255);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                const size_t from = Place(uint32_t(x), uint32_t(y), uint32_t(w), 0);
                art.letters.rgba[(size_t(y) * size_t(w) + size_t(x)) * 4 + 3] = from < data.size() ? data[from] : 0;
            }
        art.faces = std::move(faces);
        return true;
    }

    // game/extracted, once it is known; Get() reads what is there.
    inline std::filesystem::path& Disc()
    {
        static std::filesystem::path dir;
        return dir;
    }
    inline const Art& Get()
    {
        static Art art;
        static std::filesystem::path from;
        if (!Disc().empty() && from != Disc())
        {
            from = Disc();
            art = {};
            ReadSheet(from / "ui" / "menu.ddsx", art.menu);
            ReadSheet(from / "ui" / "select.ddsx", art.select);
            ReadSheet(from / "ui" / "logo.ddsx", art.logo);
            if (!ReadLetters(from / "ui" / "fonts.1080.bin", art))
                art.faces.clear();
            // Not the sizes expected: another release's files. Draw our own.
            if (art.menu.w != 1024 || art.menu.h != 128 || art.select.w != 512 || art.select.h != 64)
                art.menu = {}, art.select = {}, art.logo = {};
        }
        return art;
    }

    // Draws part of a sheet (sx1 < sx0: turned round) at dx0, dy0 - dx1, dy1 of a picture w x h, the
    // size it takes evened out. put(x, y, r, g, b, a), a: 0 - 1.
    template <class Put>
    void Stretch(const Sheet& s, float sx0, float sy0, float sx1, float sy1, float dx0, float dy0, float dx1, float dy1, int w, int h, Put put)
    {
        if (!s.w || dx1 <= dx0 || dy1 <= dy0)
            return;
        const float kx = (sx1 - sx0) / (dx1 - dx0), ky = (sy1 - sy0) / (dy1 - dy0);
        const int nx = std::clamp(int(std::ceil(std::fabs(kx))), 1, 8), ny = std::clamp(int(std::ceil(std::fabs(ky))), 1, 8);
        const int left = std::max(0, int(std::min(sx0, sx1))), right = std::min(s.w, int(std::ceil(std::max(sx0, sx1)))) - 1, top = std::max(0, int(sy0)), bottom = std::min(s.h, int(std::ceil(sy1))) - 1;
        for (int y = std::max(0, int(std::floor(dy0))); y < std::min(h, int(std::ceil(dy1))); y++)
            for (int x = std::max(0, int(std::floor(dx0))); x < std::min(w, int(std::ceil(dx1))); x++)
            {
                float sum[4] = {};
                for (int j = 0; j < ny; j++)
                    for (int i = 0; i < nx; i++)
                    {
                        const float px = float(x) + (float(i) + 0.5f) / float(nx), py = float(y) + (float(j) + 0.5f) / float(ny);
                        if (px < dx0 || px >= dx1 || py < dy0 || py >= dy1)
                            continue;
                        const float u = sx0 + (px - dx0) * kx - 0.5f, v = sy0 + (py - dy0) * ky - 0.5f, fu = std::floor(u), fv = std::floor(v);
                        for (int c = 0; c < 4; c++)
                        {
                            const int tx = std::clamp(int(fu) + (c & 1), left, right), ty = std::clamp(int(fv) + (c >> 1), top, bottom);
                            const uint8_t* p = &s.rgba[(size_t(ty) * size_t(s.w) + size_t(tx)) * 4];
                            const float a = (c & 1 ? u - fu : 1 - u + fu) * (c >> 1 ? v - fv : 1 - v + fv) * float(p[3]);
                            sum[0] += a * p[0], sum[1] += a * p[1], sum[2] += a * p[2], sum[3] += a;
                        }
                    }
                if (sum[3] > 0)
                    put(x, y, sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3], sum[3] / (255.0f * float(nx * ny)));
            }
    }
}
