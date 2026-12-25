// The game's models and textures, for the editor (customise.h): reads her, her outfits and the
// weapons from the extracted disc (never changed), and packs a repainted texture so that it
// fits the place the first one has in the game's texture pack. Plain C++17, no platform code.
#pragma once

#include "deflate.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>

namespace blades::custom
{
    namespace fs = std::filesystem;
    using Bytes = std::vector<uint8_t>;

    inline uint32_t U32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
    inline uint32_t U16(const uint8_t* p) { return uint32_t(p[0]) << 8 | p[1]; }
    inline Bytes ReadFile(const fs::path& p)
    {
        std::ifstream in(p, std::ios::binary);
        return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }
    inline bool WriteFile(const fs::path& p, const Bytes& data)   // whole, or not at all
    {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
        const fs::path part = p.wstring() + L".part";
        {
            std::ofstream out(part, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
            out.close();
            if (!out)
            {
                fs::remove(part, ec);
                return false;
            }
        }
        fs::rename(part, p, ec);
        return !ec;
    }

    // ---- Pictures ----
    struct Picture   // RGBA, 4 bytes a pixel
    {
        int w = 0, h = 0;
        Bytes rgba;
        Picture() = default;
        Picture(int w_, int h_) : w(w_), h(h_), rgba(size_t(w_) * size_t(h_) * 4) {}
        uint8_t* At(int x, int y) { return &rgba[(size_t(y) * size_t(w) + size_t(x)) * 4]; }
        const uint8_t* At(int x, int y) const { return &rgba[(size_t(y) * size_t(w) + size_t(x)) * 4]; }
        explicit operator bool() const { return w > 0; }
    };
    inline Picture Half(const Picture& m)
    {
        Picture out(std::max(1, m.w / 2), std::max(1, m.h / 2));
        for (int y = 0; y < out.h; y++)
            for (int x = 0; x < out.w; x++)
                for (int i = 0; i < 4; i++)
                {
                    const int x1 = std::min(x * 2 + 1, m.w - 1), y1 = std::min(y * 2 + 1, m.h - 1);
                    out.At(x, y)[i] = uint8_t((m.At(x * 2, y * 2)[i] + m.At(x1, y * 2)[i] + m.At(x * 2, y1)[i] + m.At(x1, y1)[i] + 2) / 4);
                }
        return out;
    }

    // Where block (x, y) of an Xbox 360 tiled texture is, in blocks. wide: its width in
    // blocks, rounded up to 32; log: 3 for 8-byte blocks, 4 for 16.
    inline uint32_t Tiled(uint32_t x, uint32_t y, uint32_t wide, uint32_t log)
    {
        const uint32_t macro = ((x >> 5) + (y >> 5) * (wide >> 5)) << (log + 7);
        const uint32_t micro = ((x & 7) + ((y & 14) << 2)) << log;
        const uint32_t o = macro + ((micro & ~15u) << 1) + (micro & 15) + ((y & 1) << 4);
        return (((o & ~511u) << 3) + ((y & 16) << 7) + ((o & 448) << 2) + ((((y & 8) >> 2) + (x >> 3)) & 3) * 64 + (o & 63)) >> log;
    }

    // ---- A block of four by four pixels ----
    using Rgb = std::array<int, 3>;
    inline Rgb From565(uint32_t c) { return { int(c >> 11) * 255 / 31, int(c >> 5 & 63) * 255 / 63, int(c & 31) * 255 / 31 }; }
    inline uint32_t To565(const float* c)
    {
        auto part = [](float v, int top) { return uint32_t(std::lround(std::clamp(v, 0.0f, 255.0f) * float(top) / 255)); };
        return part(c[0], 31) << 11 | part(c[1], 63) << 5 | part(c[2], 31);
    }
    struct Block { uint32_t c0 = 0, c1 = 0, bits = 0; };   // the colours' half
    // four: as in DXT5, where the order of the ends means nothing.
    inline void Palette(const Block& b, bool four, Rgb (&p)[4])
    {
        p[0] = From565(b.c0), p[1] = From565(b.c1), p[3] = {};
        for (size_t i = 0; i < 3; i++)
            if (four || b.c0 > b.c1)
                p[2][i] = (p[0][i] * 2 + p[1][i]) / 3, p[3][i] = (p[0][i] + p[1][i] * 2) / 3;
            else
                p[2][i] = (p[0][i] + p[1][i]) / 2;
    }
    inline int Error(const Block& b, bool four, const uint8_t (&px)[16][4])
    {
        Rgb p[4];
        Palette(b, four, p);
        int sum = 0;
        for (int k = 0; k < 16; k++)
            for (size_t i = 0; i < 3; i++)
            {
                const int d = p[b.bits >> (k * 2) & 3][i] - px[k][i];
                sum += d * d;
            }
        return sum;
    }
    // The ends that suit the pixels best when each pixel's place between them is given.
    inline Block Fit(uint32_t bits, const uint8_t (&px)[16][4])
    {
        static constexpr float kPart[4] = { 1, 0, 2 / 3.0f, 1 / 3.0f };
        float aa = 0, ab = 0, bb = 0, ax[3] = {}, bx[3] = {};
        for (int k = 0; k < 16; k++)
        {
            const float a = kPart[bits >> (k * 2) & 3], b = 1 - a;
            aa += a * a, ab += a * b, bb += b * b;
            for (int i = 0; i < 3; i++)
                ax[i] += a * px[k][i], bx[i] += b * px[k][i];
        }
        const float det = aa * bb - ab * ab;
        float ends[2][3];
        for (int i = 0; i < 3; i++)
            if (std::abs(det) > 0.01f)
                ends[0][i] = (ax[i] * bb - bx[i] * ab) / det, ends[1][i] = (bx[i] * aa - ax[i] * ab) / det;
            else
                ends[0][i] = ends[1][i] = (ax[i] + bx[i]) / 16;
        Block out{ To565(ends[0]), To565(ends[1]), bits };
        if (out.c0 < out.c1)
            std::swap(out.c0, out.c1), out.bits ^= 0x55555555;
        if (out.c0 == out.c1)
            out.bits = 0;
        return out;
    }
    // Ends along the colours' main direction, each pixel at the nearest step.
    inline Block Encode(const uint8_t (&px)[16][4])
    {
        float mean[3] = {}, cov[6] = {}, axis[3] = { 0.58f, 0.58f, 0.58f };
        for (auto& p : px)
            for (int i = 0; i < 3; i++)
                mean[i] += p[i] / 16.0f;
        for (auto& p : px)
        {
            const float r = p[0] - mean[0], g = p[1] - mean[1], b = p[2] - mean[2];
            cov[0] += r * r, cov[1] += r * g, cov[2] += r * b, cov[3] += g * g, cov[4] += g * b, cov[5] += b * b;
        }
        const int top = cov[0] >= cov[3] && cov[0] >= cov[5] ? 0 : cov[3] >= cov[5] ? 1 : 2;
        const float rows[3][3] = { { cov[0], cov[1], cov[2] }, { cov[1], cov[3], cov[4] }, { cov[2], cov[4], cov[5] } };
        if (rows[top][top] > 0.01f)
            std::copy(rows[top], rows[top] + 3, axis);
        for (int n = 0; n < 8; n++)
        {
            float v[3];
            for (int i = 0; i < 3; i++)
                v[i] = rows[i][0] * axis[0] + rows[i][1] * axis[1] + rows[i][2] * axis[2];
            const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (len < 0.001f)
                break;
            for (int i = 0; i < 3; i++)
                axis[i] = v[i] / len;
        }
        const float len = std::max(0.001f, std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]));
        float lo = 1e9f, hi = -1e9f, ends[2][3];
        for (auto& p : px)
        {
            const float t = ((p[0] - mean[0]) * axis[0] + (p[1] - mean[1]) * axis[1] + (p[2] - mean[2]) * axis[2]) / len;
            lo = std::min(lo, t), hi = std::max(hi, t);
        }
        for (int i = 0; i < 3; i++)
            ends[0][i] = mean[i] + axis[i] / len * hi, ends[1][i] = mean[i] + axis[i] / len * lo;
        Block out{ To565(ends[0]), To565(ends[1]), 0 };
        if (out.c0 < out.c1)
            std::swap(out.c0, out.c1);
        if (out.c0 == out.c1)
            return out;
        Rgb p[4];
        Palette(out, true, p);
        for (int k = 0; k < 16; k++)
        {
            int best = 0, bestD = 1 << 30;
            for (int c = 0; c < 4; c++)
            {
                int d = 0;
                for (size_t i = 0; i < 3; i++)
                    d += (p[c][i] - px[k][i]) * (p[c][i] - px[k][i]);
                if (d < bestD)
                    best = c, bestD = d;
            }
            out.bits |= uint32_t(best) << (k * 2);
        }
        return out;
    }

    // ---- A texture of the game's pack ("DxP2": names, then a "DDSx" header and a place for each) ----
    struct Texture
    {
        uint64_t at = 0;                      // in the pack
        Bytes record;                         // as it is there: pairs of (data, gap) lengths, a zlib stream
        size_t table = 0;                     // how long the pairs are
        Bytes memory;                         // unpacked, with the gaps
        int w = 0, h = 0;
        bool dxt5 = false;
        struct Level { int w, h; size_t at; uint32_t wide, x, y; };   // block (x, y) of `at` is its first
        std::vector<Level> levels;

        uint32_t Log() const { return dxt5 ? 4 : 3; }
        // The colours' half of a block, turned to the PC's byte order.
        size_t Place(const Level& l, int bx, int by) const
        {
            const size_t at_ = l.at + (size_t(Tiled(uint32_t(bx) + l.x, uint32_t(by) + l.y, l.wide, Log())) << Log());
            return at_ + (size_t(1) << Log()) <= memory.size() ? at_ : SIZE_MAX;
        }
        static Block Get(const uint8_t* p) { return { U16(p), U16(p + 2), U16(p + 4) | U16(p + 6) << 16 }; }
        static void Put(uint8_t* p, const Block& b)
        {
            const uint32_t v[4] = { b.c0, b.c1, b.bits & 0xFFFF, b.bits >> 16 };
            for (int i = 0; i < 4; i++)
                p[i * 2] = uint8_t(v[i] >> 8), p[i * 2 + 1] = uint8_t(v[i]);
        }
        Picture Decode(size_t level = 0) const
        {
            const Level& l = levels[level];
            Picture out(l.w, l.h);
            for (int by = 0; by < std::max(1, l.h / 4); by++)
                for (int bx = 0; bx < std::max(1, l.w / 4); bx++)
                {
                    const size_t from = Place(l, bx, by);
                    if (from == SIZE_MAX)
                        continue;
                    uint8_t alpha[8];
                    uint64_t steps = 0;
                    if (dxt5)
                    {
                        uint8_t a[8];
                        for (size_t i = 0; i < 8; i++)
                            a[i] = memory[from + (i ^ 1)];
                        alpha[0] = a[0], alpha[1] = a[1];
                        for (int i = 1; i < 7; i++)
                            alpha[i + 1] = a[0] > a[1] ? uint8_t((a[0] * (7 - i) + a[1] * i) / 7) : i < 5 ? uint8_t((a[0] * (5 - i) + a[1] * i) / 5) : i == 5 ? uint8_t(0) : uint8_t(255);
                        for (int i = 0; i < 6; i++)
                            steps |= uint64_t(a[2 + i]) << (i * 8);
                    }
                    const Block b = Get(&memory[from + (dxt5 ? 8 : 0)]);
                    Rgb p[4];
                    Palette(b, dxt5, p);
                    for (int k = 0; k < 16; k++)
                    {
                        const int x = bx * 4 + k % 4, y = by * 4 + k / 4;
                        if (x >= l.w || y >= l.h)
                            continue;
                        const uint32_t s = b.bits >> (k * 2) & 3;
                        uint8_t* to = out.At(x, y);
                        for (size_t i = 0; i < 3; i++)
                            to[i] = uint8_t(p[s][i]);
                        to[3] = dxt5 ? alpha[steps >> (k * 3) & 7] : s == 3 && b.c0 <= b.c1 ? uint8_t(0) : uint8_t(255);
                    }
                }
            return out;
        }
        // The record again with these colours (what is see-through stays), as long as before.
        // was: the picture as it came, to leave what hasn't changed as it is.
        bool Repaint(Picture was, Picture now, Bytes& out) const
        {
            struct Job { size_t at; uint8_t px[16][4]; Block first, best; int error; };
            std::vector<Job> jobs;
            Bytes changed = memory;
            for (const Level& l : levels)
            {
                while (now.w > l.w || now.h > l.h)
                    now = Half(now), was = Half(was);
                for (int by = 0; by < std::max(1, l.h / 4); by++)
                    for (int bx = 0; bx < std::max(1, l.w / 4); bx++)
                    {
                        Job j;
                        bool same = true;
                        for (int k = 0; k < 16; k++)
                        {
                            const int x = (bx * 4 + k % 4) % now.w, y = (by * 4 + k / 4) % now.h;
                            std::memcpy(j.px[k], now.At(x, y), 4);
                            same = same && !std::memcmp(j.px[k], was.At(x, y), 3);
                        }
                        const size_t at_ = same ? SIZE_MAX : Place(l, bx, by);
                        if (at_ == SIZE_MAX)
                            continue;
                        j.at = at_ + (dxt5 ? 8 : 0), j.first = Get(&memory[j.at]);
                        jobs.push_back(j);
                    }
            }
            for (Job& j : jobs)
            {
                j.best = Encode(j.px), j.error = Error(j.best, true, j.px);
                const Block again = Fit(j.best.bits, j.px);
                if (const int e = Error(again, true, j.px); e < j.error)
                    j.best = again, j.error = e;
            }
            const size_t room = record.size() - table;
            // The pattern a block had, or one used shortly before, packs far better than a new one:
            // take it where the eye won't tell, and less and less strictly until it all fits.
            // At the very last (a noisy picture all over) the picture itself is softened.
            for (int slack = 48, soften = 0; soften <= 4; slack *= 3)
            {
                if (slack > 48 * 243)
                {
                    slack = 48 * 27, soften++;
                    for (Job& j : jobs)
                    {
                        int mean[3] = {};
                        for (auto& p : j.px)
                            for (int i = 0; i < 3; i++)
                                mean[i] += p[i];
                        for (auto& p : j.px)
                            for (int i = 0; i < 3; i++)
                                p[i] = uint8_t((p[i] * (4 - soften) + mean[i] / 16 * soften) / 4);
                        j.best = Encode(j.px), j.error = Error(j.best, true, j.px);
                    }
                }
                std::array<uint32_t, 48> recent{};
                size_t next = 0;
                for (const Job& j : jobs)
                {
                    Block pick = j.best;
                    int most = j.error + j.error / 4 + slack, least = 1 << 30;
                    auto attempt = [&](uint32_t bits, int extra) {
                        const Block b = Fit(bits, j.px);
                        if (const int e = Error(b, true, j.px) + extra; e <= most && e < least)
                            pick = b, least = e;
                    };
                    attempt(j.first.bits, 0);
                    if (slack > 48)
                        for (uint32_t bits : recent)
                            attempt(bits, 0);
                    if (std::find(recent.begin(), recent.end(), pick.bits) == recent.end())
                        recent[next++ % recent.size()] = pick.bits;
                    Put(&changed[j.at], pick);
                }
                Bytes raw, packed;
                for (size_t i = 0, p = 0; i + 8 <= table; i += 8)
                {
                    const size_t n = U32(&record[i]);
                    raw.insert(raw.end(), changed.begin() + ptrdiff_t(p), changed.begin() + ptrdiff_t(p + n));
                    p += n + U32(&record[i + 4]);
                }
                if (!zip::Deflate(raw, room, packed))
                    continue;
                out.assign(record.begin(), record.begin() + ptrdiff_t(table));
                out.insert(out.end(), packed.begin(), packed.end());
                return true;
            }
            return false;
        }
    };

    class Pack
    {
    public:
        bool Open(const fs::path& file)
        {
            m_in.open(file, std::ios::binary);
            uint8_t head[0x30];
            if (!Read(0, head, sizeof(head)) || std::memcmp(head, "DxP2", 4))
                return false;
            const uint32_t meta = U32(head + 12);
            if (meta > (16u << 20))
                return false;
            m_meta.resize(meta);
            if (!Read(0x10, m_meta.data(), meta))
                return false;
            const uint32_t names = U32(head + 16), count = U32(head + 20), heads = U32(head + 24), places = U32(head + 32);
            if (uint64_t(names) + uint64_t(count) * 4 > meta || uint64_t(heads) + uint64_t(count) * 32 > meta || uint64_t(places) + uint64_t(count) * 16 > meta)
                return false;
            for (uint32_t i = 0; i < count; i++)
            {
                std::string name;
                for (uint32_t at = U32(&m_meta[names + i * 4]); at < meta && m_meta[at] && m_meta[at] != '*'; at++)
                    name += char(m_meta[at]);
                m_at[name] = { heads + i * 32, places + i * 16 };
            }
            return true;
        }
        bool Get(const std::string& name, Texture& t)
        {
            const auto it = m_at.find(name);
            if (it == m_at.end())
                return false;
            const uint8_t *head = &m_meta[it->second.first], *place = &m_meta[it->second.second];
            const uint32_t size = U32(place + 12), memory = U32(head + 24), packed = U32(head + 28);
            if ((head[7] != 0x52 && head[7] != 0x54) || !(head[8] & 0x80) || size > (64u << 20) || memory > (64u << 20) || packed > size || (size - packed) % 8)
                return false;
            t = {};
            t.at = U32(place), t.dxt5 = head[7] == 0x54, t.w = int(U16(head + 12)), t.h = int(U16(head + 14)), t.table = size - packed;
            t.record.resize(size);
            Bytes raw;
            if (t.w < 4 || t.h < 4 || !Read(t.at, t.record.data(), size) || !zip::Inflate(&t.record[t.table], packed, raw, memory))
                return false;
            t.memory.resize(memory);
            for (size_t i = 0, from = 0, to = 0; i + 8 <= t.table; i += 8)
            {
                const size_t n = U32(&t.record[i]);
                if (from + n > raw.size() || to + n > memory)
                    return false;
                std::copy_n(raw.begin() + ptrdiff_t(from), n, t.memory.begin() + ptrdiff_t(to));
                from += n, to += n + U32(&t.record[i + 4]);
            }
            // Its sizes, each half the one before: whole tiles of 32 x 32 blocks; those of 16 pixels
            // and less share one, each at its own spot in it.
            size_t at = 0;
            for (int w = t.w, h = t.h; std::min(w, h) >= 4; w /= 2, h /= 2)
            {
                Texture::Level l{ w, h, at, (uint32_t(w / 4) + 31) & ~31u, 0, 0 };
                const bool tail = at && std::min(w, h) <= 16;
                if (tail)
                    (w > h ? l.y : l.x) = uint32_t(std::min(w, h)) / 4;
                else
                    at += (size_t(l.wide) * ((uint32_t(h / 4) + 31) & ~31u)) << t.Log();
                if (l.at >= memory)
                    break;
                t.levels.push_back(l);
            }
            return !t.levels.empty();
        }

    private:
        bool Read(uint64_t at, uint8_t* to, size_t n)
        {
            m_in.clear();
            m_in.seekg(std::streamoff(at));
            m_in.read(reinterpret_cast<char*>(to), std::streamsize(n));
            return size_t(m_in.gcount()) == n;
        }
        std::ifstream m_in;
        Bytes m_meta;
        std::map<std::string, std::pair<uint32_t, uint32_t>> m_at;
    };

    // ---- Models ("GRP1": named pieces; a "DynModel" has textures' names, materials, points) ----
    struct Vertex { float u = 0, v = 0, x = 0, y = 0, z = 0, nx = 0, ny = 0, nz = 0; };   // x out of the front, y to its left, z up
    struct Part
    {
        std::vector<Vertex> verts;
        std::vector<uint16_t> tris;
        int sheet = -1;
    };
    struct Model
    {
        std::vector<Part> parts;
        std::vector<std::string> textures;   // what a part's `sheet` means

        bool Load(const Bytes& file, const std::string& name, bool weapon)
        {
            *this = {};
            const Bytes data = Piece(file, name);
            auto room = [](const Bytes& b, uint64_t at, uint64_t n) { return at + n <= b.size(); };
            if (data.size() < 0x40)
                return false;
            const uint32_t list = 0x18 + U32(&data[0x18]), count = U32(&data[4]);
            std::vector<std::string> names;
            for (uint32_t i = 0; i < count && room(data, list + i * 4, 4); i++)
            {
                std::string s;
                for (size_t at = 0x18 + size_t(U32(&data[list + i * 4])); at < data.size() && data[at] && data[at] != '*'; at++)
                    s += char(data[at]);
                names.push_back(s);
            }
            // Two streams: materials and points; which bones and materials the pieces have.
            Bytes raw, skin;
            for (size_t at = 0; at + 2 < data.size() && skin.empty();)
            {
                Bytes& to = raw.empty() ? raw : skin;
                size_t used = 0;
                if (data[at] == 0x78 && data[at + 1] == 0xDA && zip::Inflate(&data[at], data.size() - at, to, 32u << 20, &used) && to.size() > 64)
                    at += used;
                else
                    to.clear(), at++;
            }
            if (raw.size() < 16)
                return false;
            const uint32_t materials = U32(&raw[0]), materialCount = U32(&raw[4]), heads = U32(&raw[8]), sets = U32(&raw[12]);
            if (!room(raw, materials, uint64_t(materialCount) * 0x98) || sets > 16 || !room(raw, heads, uint64_t(sets) * 24))
                return false;
            struct Set { std::vector<Vertex> verts; std::vector<uint16_t> index; };
            std::vector<Set> all(sets);
            size_t at = heads + size_t(sets) * 24;
            for (uint32_t s = 0; s < sets; s++)
            {
                const uint8_t* h = &raw[heads + s * 24];
                const uint32_t n = U32(h), stride = U32(h + 4), indexBytes = U32(h + 8), layout = U32(h + 16), fields = U32(h + 20);
                if (n > 65536 || stride > 128 || fields > 16 || !room(raw, layout, fields * 12) || !room(raw, at, uint64_t(n) * stride + indexBytes))
                    return false;
                uint32_t place = UINT32_MAX, placeKind = 0, uv = UINT32_MAX, offset = 0;
                for (uint32_t f = 0; f < fields; f++)
                {
                    const uint32_t kind = U32(&raw[layout + f * 12]), use = U32(&raw[layout + f * 12 + 4]), index = U32(&raw[layout + f * 12 + 8]);
                    if (use == 0 && index == 0)
                        place = offset, placeKind = kind;
                    if (use == 3 && index == 0 && kind == 0xF0000)
                        uv = offset;
                    offset += kind == 0x100000 ? 8 : kind == 0x20000 ? 12 : kind == 0x10000 ? 8 : kind == 0x30000 ? 16 : 4;
                }
                if (place == UINT32_MAX || uv == UINT32_MAX || offset != stride || (placeKind != 0x100000 && placeKind != 0x20000))
                    return false;
                for (uint32_t i = 0; i < n; i++)
                {
                    const uint8_t* v = &raw[at + size_t(i) * stride];
                    float p[3];
                    for (int k = 0; k < 3; k++)
                        if (placeKind == 0x20000)
                        {
                            const uint32_t bits = U32(v + place + k * 4);
                            std::memcpy(&p[k], &bits, 4);
                        }
                        else
                            p[k] = HalfFloat(U16(v + place + k * 2));
                    // The game's: x to the model's left, y up, z out of its back.
                    all[s].verts.push_back({ HalfFloat(U16(v + uv)), HalfFloat(U16(v + uv + 2)), -p[2], p[0], p[1], 0, 0, 0 });
                }
                at += size_t(n) * stride;
                for (uint32_t i = 0; i + 1 < indexBytes; i += 2)
                    all[s].index.push_back(uint16_t(U16(&raw[at + i])));
                at += indexBytes;
            }
            auto add = [&](uint32_t material, uint32_t set, uint32_t firstIndex, uint32_t faces) {
                if (set >= sets || material >= materialCount || uint64_t(firstIndex) + uint64_t(faces) * 3 > all[set].index.size())
                    return;
                const uint32_t texture = U32(&raw[materials + material * 0x98 + 0x48]);
                if (texture >= names.size())
                    return;
                Part p;
                std::map<uint16_t, uint16_t> to;
                for (uint32_t i = 0; i < faces * 3; i++)
                {
                    const uint16_t v = all[set].index[firstIndex + i];
                    if (v >= all[set].verts.size())
                        return;
                    const auto [it, fresh] = to.emplace(v, uint16_t(p.verts.size()));
                    if (fresh)
                        p.verts.push_back(all[set].verts[v]);
                    p.tris.push_back(it->second);
                }
                size_t sheet = size_t(std::find(textures.begin(), textures.end(), names[texture]) - textures.begin());
                if (sheet == textures.size())
                    textures.push_back(names[texture]);
                p.sheet = int(sheet);
                parts.push_back(std::move(p));
            };
            if (weapon)
                for (uint32_t s = 0; s < sets; s++)
                    add(0, s, 0, uint32_t(all[s].index.size() / 3));
            else
            {
                // Her body and her hair: how long each set of pieces is, then the sets.
                size_t count_ = 0, end = 0;
                for (size_t n = 1; n <= 8 && !count_ && room(skin, 0, n * 4); n++)
                    if ((end += U32(&skin[n * 4 - 4])) + n * 4 == skin.size())
                        count_ = n;
                for (size_t set = 0, base = count_ * 4 + 4; set < count_; base += U32(&skin[set * 4]), set++)
                {
                    uint32_t n = 0;
                    for (size_t k = 0; k < 4 && !n && room(skin, base + k * 4, 8); k++)
                        if (const uint32_t a = U32(&skin[base + k * 4]); a && a < 64 && U32(&skin[base + k * 4 + 4]) == 0x30 + a * 32)
                            n = a;
                    // A piece: material, points, bones, first point, points, first index, faces.
                    for (uint32_t k = 0; k < n && room(skin, base + 0x30, uint64_t(n) * 32); k++)
                    {
                        const uint8_t* e = &skin[base + 0x30 + k * 32];
                        add(U32(e), U32(e + 4), U32(e + 20), U32(e + 24));
                    }
                }
            }
            if (weapon)
                Lay(name == "weapon_skyguard_rifle_dynModel");   // its stock is the far end
            Normals();
            return !parts.empty();
        }

    private:
        static float HalfFloat(uint32_t h)
        {
            const uint32_t e = h >> 10 & 31, m = h & 1023;
            const float v = e ? std::ldexp(float(m | 1024), int(e) - 25) : std::ldexp(float(m), -24);
            return h & 0x8000 ? -v : v;
        }
        static Bytes Piece(const Bytes& b, const std::string& name)
        {
            if (b.size() < 0x20 || std::memcmp(b.data(), "GRP1", 4))
                return {};
            const uint32_t names = U32(&b[16]), pieces = U32(&b[24]), count = U32(&b[28]);
            size_t from = 0, to = b.size();
            for (int pass = 0; pass < 2; pass++)
                for (uint32_t i = 0; i < count && pieces + uint64_t(i) * 12 + 12 <= b.size(); i++)
                {
                    const uint8_t* e = &b[pieces + i * 12];
                    const size_t at = U32(e + 4), label = names + size_t(U16(e + 8)) * 4;
                    if (pass && at > from)
                        to = std::min(to, at);
                    if (pass || label + 4 > b.size())
                        continue;
                    const size_t s = U32(&b[label]);
                    if (s + name.size() < b.size() && !std::memcmp(&b[s], name.c_str(), name.size() + 1))
                        from = at;
                }
            return from && from < to ? Bytes(b.begin() + ptrdiff_t(from), b.begin() + ptrdiff_t(to)) : Bytes();
        }
        // A weapon with its longest side up and its thinnest towards you. A gun's beam and what
        // else is far off from the rest is left out: it would make the weapon itself tiny.
        void Lay(bool over)
        {
            float lo[3], hi[3];
            for (int k = 0; k < 3; k++)
            {
                std::vector<float> all;
                for (const Part& p : parts)
                    for (const Vertex& v : p.verts)
                        all.push_back((&v.x)[k]);
                if (all.empty())
                    return;
                std::sort(all.begin(), all.end());
                lo[k] = all[all.size() / 50], hi[k] = all[all.size() - 1 - all.size() / 50];
            }
            const float slack = 0.35f * std::max({ hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2] });
            for (Part& p : parts)
            {
                std::vector<uint16_t> kept;
                for (size_t t = 0; t + 2 < p.tris.size(); t += 3)
                {
                    bool close = true;
                    for (size_t n = 0; n < 3; n++)
                        for (int k = 0; k < 3; k++)
                            if (const float a = (&p.verts[p.tris[t + n]].x)[k]; a < lo[k] - slack || a > hi[k] + slack)
                                close = false;
                    if (close)
                        kept.insert(kept.end(), p.tris.begin() + ptrdiff_t(t), p.tris.begin() + ptrdiff_t(t + 3));
                }
                p.tris = std::move(kept);
            }
            int up = 0, out = 0;
            for (int k = 1; k < 3; k++)
            {
                if (hi[k] - lo[k] > hi[up] - lo[up])
                    up = k;
                if (hi[k] - lo[k] <= hi[out] - lo[out])
                    out = k;
            }
            if (up == out)
                return;
            const int side = 3 - up - out;
            const bool turns = (up - out + 3) % 3 == 2;   // x, y, z in their order, or the other hand's
            const float upwards = (hi[up] >= -lo[up]) != over ? 1.0f : -1.0f;
            for (Part& p : parts)
                for (Vertex& v : p.verts)
                {
                    const float a[3] = { v.x, v.y, v.z };
                    v.x = a[out], v.y = (turns ? 1.0f : -1.0f) * upwards * a[side], v.z = upwards * a[up];
                }
        }
        // Smooth over the seams between pieces: points in one place share their direction.
        void Normals()
        {
            std::map<std::array<int, 3>, std::array<float, 3>> sum;
            auto key = [](const Vertex& v) { return std::array<int, 3>{ int(std::lround(v.x * 4096)), int(std::lround(v.y * 4096)), int(std::lround(v.z * 4096)) }; };
            for (int pass = 0; pass < 2; pass++)
                for (Part& p : parts)
                {
                    if (pass)
                    {
                        for (Vertex& v : p.verts)
                        {
                            const auto& n = sum[key(v)];
                            const float len = std::max(1e-12f, std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]));
                            v.nx = n[0] / len, v.ny = n[1] / len, v.nz = n[2] / len;
                        }
                        continue;
                    }
                    for (size_t t = 0; t + 2 < p.tris.size(); t += 3)
                    {
                        const Vertex &a = p.verts[p.tris[t]], &b = p.verts[p.tris[t + 1]], &c = p.verts[p.tris[t + 2]];
                        const float e[3] = { b.x - a.x, b.y - a.y, b.z - a.z }, f[3] = { c.x - a.x, c.y - a.y, c.z - a.z };
                        // The game's triangles go round the other way: its axes are left-handed.
                        const float n[3] = { f[1] * e[2] - f[2] * e[1], f[2] * e[0] - f[0] * e[2], f[0] * e[1] - f[1] * e[0] };
                        for (const Vertex* v : { &a, &b, &c })
                        {
                            auto& to = sum[key(*v)];
                            for (size_t k = 0; k < 3; k++)
                                to[k] += n[k];
                        }
                    }
                }
        }
    };
}
