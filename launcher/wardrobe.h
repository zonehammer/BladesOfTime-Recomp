// What the editor (customise.h) can change: her looks, Zero, Michelle, the swords and the guns;
// which part of their textures is hair, skin or clothes; and what the player made of them,
// saved in <hdd>\customise. The game's own files are never changed: for each texture that is
// different, customise\game has the bytes the game is to get instead (blades_custom.cpp).
#pragma once

#include "easel.h"

#include <functional>

namespace blades::custom
{
    // ---- Things and their looks ----
    // A look with the same key is one look: her hair is the same in all her outfits.
    struct Choice { const wchar_t* name; const char* key; };
    struct Thing
    {
        const wchar_t* name;
        const char *file, *model;
        bool weapon;
        std::vector<Choice> parts;
    };
    inline const std::vector<Thing>& Things()
    {
        static const std::vector<Thing> all = [] {
            std::vector<Thing> t;
            auto her = [&](const wchar_t* name, const char* file, const char* model, const char* clothes, const wchar_t* called) {
                t.push_back({ name, file, model, false, { { L"Hair", "ayumi_hair" }, { L"Skin", "ayumi_skin" }, { L"Eyes", "ayumi_eyes" }, { called, clothes } } });
            };
            her(L"Ayumi: base costume", "ayumi_base", "ayumi_base_DynModel", "ayumi_base", L"Outfit");
            her(L"Ayumi: winter costume", "ayumi_winter", "ayumi_winter_DynModel", "ayumi_winter", L"Outfit");
            her(L"Ayumi: Skyguard costume", "ayumi_skyguard", "ayumi_skyguard_DynModel", "ayumi_skyguard", L"Outfit");
            her(L"Ayumi: dragon form", "ayumi_dragon", "ayumi_dragon_DynModel", "ayumi_dragon", L"Scales");
            t.push_back({ L"Zero", "zero_body", "zero_DynModel", false, { { L"Skin", "zero_skin" }, { L"Hair", "zero_hair" }, { L"Outfit", "zero_outfit" } } });
            t.push_back({ L"Michelle", "michelle_body", "michelle_DynModel", false,
                          { { L"Hair", "michelle_hair" }, { L"Skin", "michelle_skin" }, { L"Eyes", "michelle_eyes" }, { L"Outfit", "michelle_outfit" } } });
            auto weapon = [&](const wchar_t* name, const char* file, const char* model) { t.push_back({ name, file, model, true, { { L"All of it", file } } }); };
            weapon(L"Katanas", "weapon_katana", "katana_DynModel");
            weapon(L"Swords of Anger", "weapon_sword_1", "weapon_sword_1_DynModel");
            weapon(L"Swords of the Shining Star", "weapon_sword_2", "weapon_sword_2_DynModel");
            weapon(L"Swords of Emerald Light", "weapon_sword_3", "weapon_sword_3_DynModel");
            weapon(L"Swords of Dragon Might", "weapon_sword_4", "weapon_sword_4_DynModel");
            weapon(L"Swords of Blood Ruby", "weapon_sword_5", "weapon_sword_5_DynModel");
            weapon(L"Swords of the Golem Age", "weapon_sword_6", "weapon_sword_6_DynModel");
            weapon(L"Swords of Swift Revenge", "weapon_gunblade", "gunblade_DynModel");
            weapon(L"Chaos Swords of the Vicar", "weapon_vicarsword", "weapon_VicarSword_DynModel");
            weapon(L"Rifle", "weapon_musket", "weapon_musket_DynModel");
            weapon(L"Rifle of the Ancient Star", "weapon_minigun", "weapon_minigun_dynModel");
            weapon(L"Old Wars Rifle", "weapon_skyguard_rifle", "weapon_skyguard_rifle_dynModel");
            weapon(L"Rifle of the Chaos Stone", "weapon_shutgun", "weapon_shutgun_dynModel");
            weapon(L"Rifle of Blazing Death", "weapon_minigun_2", "weapon_minigun_2_dynModel");
            return t;
        }();
        return all;
    }

    // ---- Which part of a texture is what ----
    // The textures the things above wear: every one the editor may change.
    struct Dye { const char* key; char part; };   // part: h hair, s skin, e eyes, o the rest; * all of it
    struct Cloth { const char* texture; std::vector<Dye> dyes; };
    inline const std::vector<Cloth>& Cloths()
    {
        static const std::vector<Cloth> all = [] {
            std::vector<Cloth> c = {
                { "ayumi_hairs_d", { { "ayumi_hair", '*' } } },
                { "ayumi_eyes_d", { { "ayumi_eyes", 'e' } } },
                { "eye_dragon_d", { { "ayumi_eyes", 'e' } } },
                { "ayumi_base_d", { { "ayumi_hair", 'h' }, { "ayumi_skin", 's' }, { "ayumi_base", 'o' } } },
                { "ayumi_winter_d", { { "ayumi_hair", 'h' }, { "ayumi_skin", 's' }, { "ayumi_winter", 'o' } } },
                { "ayumi_fur_d", { { "ayumi_winter", '*' } } },
                { "ayumi_skyguard_d", { { "ayumi_hair", 'h' }, { "ayumi_skin", 's' }, { "ayumi_skyguard", 'o' } } },
                { "ayumi_dragon_d", { { "ayumi_hair", 'h' }, { "ayumi_skin", 's' }, { "ayumi_dragon", 'o' } } },
                { "zegro_d", { { "zero_skin", 's' }, { "zero_hair", 'h' }, { "zero_outfit", 'o' } } },
                { "zegro_hair_d", { { "zero_hair", '*' } } },
                { "michel_base_d", { { "michelle_hair", 'h' }, { "michelle_skin", 's' }, { "michelle_outfit", 'o' } } },
                { "michel_hair_d", { { "michelle_hair", '*' } } },
                { "eye_michel_d", { { "michelle_eyes", 'e' } } },
            };
            static std::vector<std::string> names;
            names.reserve(64);
            for (const Thing& t : Things())
                if (t.weapon)
                {
                    names.push_back(std::string(t.file) + "_d");
                    c.push_back({ names.back().c_str(), { { t.file, '*' } } });
                }
            return c;
        }();
        return all;
    }

    using Shape = std::vector<std::array<float, 2>>;
    // How far (x, y) is inside a shape, in pixels; negative outside.
    inline float Depth(const Shape& s, float x, float y)
    {
        bool in = false;
        float least = 1e9f;
        for (size_t i = 0, j = s.size() - 1; i < s.size(); j = i++)
        {
            const float ax = s[j][0], ay = s[j][1], bx = s[i][0], by = s[i][1];
            if ((by > y) != (ay > y) && x < (ax - bx) * (y - by) / (ay - by) + bx)
                in = !in;
            const float dx = bx - ax, dy = by - ay, t = std::clamp(((x - ax) * dx + (y - ay) * dy) / std::max(1e-6f, dx * dx + dy * dy), 0.0f, 1.0f);
            least = std::min(least, std::hypot(x - ax - dx * t, y - ay - dy * t));
        }
        return in ? least : -least;
    }
    inline Bytes Weight(const std::string& texture, char part, const Picture& m)
    {
        if (part == '*')
            return {};
        Bytes out(size_t(m.w) * size_t(m.h));
        const float k = float(m.w) / 1024;   // the shapes are for the textures' own 1024 pixels
        if (part == 'e')   // the iris, and Ayumi's glint of it at the side
        {
            const float w = float(m.w);
            for (int y = 0; y < m.h; y++)
                for (int x = 0; x < m.w; x++)
                {
                    float in = 0.113f * w - std::hypot(float(x) + 0.5f - 0.629f * w, float(y) + 0.5f - 0.633f * w);
                    if (texture == "ayumi_eyes_d")
                        in = std::max(in, 0.095f * w - std::hypot(float(x) + 0.5f - 0.902f * w, float(y) + 0.5f - 0.902f * w));
                    out[size_t(y) * size_t(m.w) + size_t(x)] = uint8_t(std::clamp(in * 160 / w * 2 + 0.5f, 0.0f, 1.0f) * 255);
                }
            return out;
        }
        // Her head is the same drawing on each outfit's texture, at another place.
        static const Shape kCrown = { { 783, 48 }, { 800, 58 }, { 822, 72 }, { 850, 88 }, { 880, 101 }, { 903, 112 }, { 925, 110 }, { 938, 124 }, { 942, 145 }, { 938, 168 },
                                      { 928, 186 }, { 922, 202 }, { 1030, 202 }, { 1030, -10 }, { 783, -10 } },
                           kTuft = { { 700, 92 }, { 722, 68 }, { 750, 54 }, { 778, 46 }, { 768, 16 }, { 690, 70 }, { 684, 128 }, { 693, 108 } };
        float dx = 0, dy = 0;
        bool hers = true;
        std::vector<Shape> hair, bare, never;   // bare: the only places that can be skin (none: anywhere)
        auto box = [](float x0, float y0, float x1, float y1) { return Shape{ { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } }; };
        if (texture == "ayumi_base_d")
            never = { box(552, -9, 692, 158), box(170, 318, 318, 392), box(950, 228, 1034, 306) };
        else if (texture == "ayumi_skyguard_d")
            dx = -125, never = { box(384, -9, 520, 160), box(705, 236, 800, 288), box(405, 160, 480, 245) };
        else if (texture == "ayumi_dragon_d")
        {
            never = { box(405, -9, 545, 70), box(552, -9, 692, 160), box(950, 228, 1034, 306) };
            bare = { { { 690, 90 }, { 780, 40 }, { 1024, 100 }, { 960, 200 }, { 905, 215 }, { 960, 235 }, { 945, 300 }, { 880, 305 }, { 885, 225 }, { 850, 240 }, { 780, 250 }, { 668, 215 }, { 680, 150 } } };
        }
        else if (texture == "ayumi_winter_d")
        {
            dx = -497, dy = 607, never = { box(222, 450, 514, 608) };
            hair.push_back({ { 410, 795 }, { 545, 795 }, { 545, 860 }, { 500, 885 }, { 440, 885 }, { 405, 850 } });
        }
        else if (texture == "michel_base_d")
        {
            hers = false;
            hair = { { { 290, 55 }, { 350, 60 }, { 420, 95 }, { 455, 140 }, { 462, 190 }, { 492, 245 }, { 585, 205 }, { 570, 110 }, { 530, 45 }, { 480, -10 }, { 300, -10 } },
                     { { 285, 55 }, { 235, 70 }, { 175, 105 }, { 145, 150 }, { 128, 205 }, { 105, 245 }, { 30, 210 }, { 10, 150 }, { 150, 75 }, { 270, -10 } } };
            never = { box(-9, -9, 142, 158), box(142, -9, 278, 72) };
        }
        else if (texture == "zegro_d")
        {
            hers = false;
            hair = { { { 185, 530 }, { 178, 580 }, { 160, 605 }, { 125, 640 }, { -9, 640 }, { -9, 545 }, { 120, 522 }, { 230, 516 } },
                     { { 380, 530 }, { 388, 590 }, { 410, 605 }, { 435, 640 }, { 540, 640 }, { 540, 545 }, { 420, 522 }, { 330, 516 } } };
            bare = { box(-9, 512, 560, 870), box(690, 60, 1034, 312), box(90, 780, 620, 1034), box(840, 940, 1000, 1034) };
            never = { box(-9, 740, 135, 850), box(-9, 386, 120, 510), box(215, 386, 330, 510), box(540, 510, 640, 625) };
        }
        if (hers)
            for (const Shape* s : { &kCrown, &kTuft })
            {
                Shape moved = *s;
                for (auto& p : moved)
                    p = { p[0] + dx, p[1] + dy };
                hair.push_back(std::move(moved));
            }
        const bool zero = texture == "zegro_d", dragon = texture == "ayumi_dragon_d";
        auto step = [](float a, float b, float v) { return std::clamp((v - a) / (b - a), 0.0f, 1.0f); };
        auto within = [&](const std::vector<Shape>& shapes, float x, float y, float soft) {
            float in = -1e9f;
            for (const Shape& s : shapes)
                in = std::max(in, Depth(s, x, y));
            return std::clamp(in / soft + 0.5f, 0.0f, 1.0f);
        };
        for (int y = 0; y < m.h; y++)
            for (int x = 0; x < m.w; x++)
            {
                const float px = (float(x) + 0.5f) / k, py = (float(y) + 0.5f) / k;
                float w = 0;
                if (within(never, px, py, 1) < 0.5f)
                {
                    const float crown = within(hair, px, py, 10);
                    // Skin by its colour: warmer and lighter than leather, less red than lips.
                    const uint8_t* c = m.At(x, y);
                    const float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f, green = r > 0 ? (r - g) / r : 0, blue = r > 0 ? (r - b) / r : 0;
                    float skin = zero   ? step(0.16f, 0.26f, r) * step(0.07f, 0.13f, green) * step(0.10f, 0.16f, blue) * (1 - step(0.42f, 0.55f, blue))
                                 : dragon ? step(0.25f, 0.40f, r) * (1 - step(0.62f, 0.75f, green))
                                          : step(0.40f, 0.54f, r) * step(0.12f, 0.20f, green) * (1 - step(0.46f, 0.56f, green)) * step(0.24f, 0.34f, blue) * (1 - step(0.66f, 0.76f, blue));
                    if (!bare.empty())
                        skin *= within(bare, px, py, 6);
                    skin *= 1 - crown;
                    w = part == 'h' ? crown : part == 's' ? skin : (1 - crown) * (1 - skin);
                }
                out[size_t(y) * size_t(m.w) + size_t(x)] = uint8_t(w * 255 + 0.5f);
            }
        // The lips, brows and lids aren't clothes: none of the face is.
        if (part == 'o')
        {
            Shape face = { { 700, 92 }, { 778, 46 }, { 905, 112 }, { 945, 130 }, { 925, 200 }, { 860, 235 }, { 780, 240 }, { 690, 200 } };
            if (texture == "michel_base_d")
                face = { { 150, 150 }, { 285, 55 }, { 460, 150 }, { 480, 245 }, { 390, 330 }, { 215, 330 }, { 110, 245 } };
            else if (zero)
                face = { { 180, 520 }, { 385, 520 }, { 440, 640 }, { 400, 720 }, { 270, 800 }, { 160, 720 }, { 120, 640 } };
            for (auto& p : face)
                p = { p[0] + dx, p[1] + dy };
            for (int y = 0; y < m.h; y++)
                for (int x = 0; x < m.w; x++)
                    if (const float in = within({ face }, (float(x) + 0.5f) / k, (float(y) + 0.5f) / k, 6); in > 0)
                    {
                        uint8_t& w = out[size_t(y) * size_t(m.w) + size_t(x)];
                        w = uint8_t(float(w) * (1 - in));
                    }
        }
        return out;
    }

    // ---- What the player made ----
    //   customise\looks.txt            a line for each look: key = RRGGBB strength brightness
    //   customise\paint\<texture>      "BTPAINT1", width, height (4 bytes each), the layer (a zlib stream)
    //   customise\game\<texture>.tex   for the game: see Bake
    class Wardrobe
    {
    public:
        std::map<std::string, Look> looks;
        std::map<std::string, Picture> paint;

        Wardrobe() = default;
        explicit Wardrobe(fs::path folder) : m_folder(std::move(folder)) {}
        const fs::path& Folder() const { return m_folder; }
        void Load()
        {
            looks.clear(), paint.clear();
            std::ifstream in(m_folder / "looks.txt");
            for (std::string line; std::getline(in, line);)
            {
                char key[64];
                unsigned rgb = 0;
                int strength = 0, bright = 100;
                if (std::sscanf(line.c_str(), "%63s = %x %d %d", key, &rgb, &strength, &bright) == 4)
                    looks[key] = { { uint8_t(rgb >> 16), uint8_t(rgb >> 8), uint8_t(rgb) }, std::clamp(strength, 0, 100), std::clamp(bright, 30, 200) };
            }
            for (const Cloth& c : Cloths())
            {
                const Bytes b = ReadFile(m_folder / "paint" / c.texture);
                Bytes raw;
                if (b.size() < 20 || std::memcmp(b.data(), "BTPAINT1", 8))
                    continue;
                Picture p(int(std::min(U32(&b[8]), 4096u)), int(std::min(U32(&b[12]), 4096u)));
                if (zip::Inflate(&b[16], b.size() - 16, raw, p.rgba.size()) && raw.size() == p.rgba.size())
                    p.rgba = std::move(raw), paint[c.texture] = std::move(p);
            }
        }
        // Keeps it, and makes the textures for the game. progress: how many of how many are done.
        // What went wrong, or nothing.
        std::string Save(const fs::path& packFile, const std::function<void(int, int)>& progress = {})
        {
            Pack pack;
            if (!pack.Open(packFile))
                return "the game's textures can't be read";
            std::string text = "# Blades of Time Recomp: the colours chosen in the launcher (Customise Game)\n";
            for (auto& [key, l] : looks)
                if (!l.Plain())
                {
                    char line[128];
                    std::snprintf(line, sizeof(line), "%s = %02X%02X%02X %d %d\n", key.c_str(), l.tint.r, l.tint.g, l.tint.b, l.strength, l.brightness);
                    text += line;
                }
            if (!WriteFile(m_folder / "looks.txt", Bytes(text.begin(), text.end())))
                return "the folder game\\hdd\\customise can't be written";
            std::error_code ec;
            int done = 0;
            std::string wrong;
            for (const Cloth& c : Cloths())
            {
                if (progress)
                    progress(done++, int(Cloths().size()));
                const auto at = paint.find(c.texture);
                const bool painted = at != paint.end() && HasPaint(at->second);
                const fs::path layer = m_folder / "paint" / c.texture, made = m_folder / "game" / (std::string(c.texture) + ".tex");
                if (painted)
                {
                    zip::Writer w;
                    w.out.assign({ 'B', 'T', 'P', 'A', 'I', 'N', 'T', '1' });
                    Put(w.out, uint32_t(at->second.w)), Put(w.out, uint32_t(at->second.h));
                    w.out.insert(w.out.end(), { 0x78, 0xDA });
                    zip::Compress(at->second.rgba, w);
                    w.Bits(3, 3), w.Bits(0, 7), w.Align();
                    w.out.insert(w.out.end(), 4, 0);   // no checksum: only Inflate above reads it
                    if (!WriteFile(layer, w.out))
                        wrong = "the paint can't be written";
                }
                else
                    fs::remove(layer, ec);
                bool dyed = false;
                for (const Dye& d : c.dyes)
                    dyed = dyed || !looks[d.key].Plain();
                if (!painted && !dyed)
                {
                    fs::remove(made, ec);
                    continue;
                }
                if (std::string s = Bake(pack, c, painted ? &at->second : nullptr, made); !s.empty())
                    wrong = s;
            }
            return wrong;
        }
        void Remove()
        {
            std::error_code ec;
            for (const Cloth& c : Cloths())
                fs::remove(m_folder / "paint" / c.texture, ec), fs::remove(m_folder / "game" / (std::string(c.texture) + ".tex"), ec);
            fs::remove(m_folder / "looks.txt", ec);
            for (const char* sub : { "paint", "game" })   // only if nothing else is in them
                fs::remove(m_folder / sub, ec);
            fs::remove(m_folder, ec);
            looks.clear(), paint.clear();
        }
        static bool HasPaint(const Picture& p)
        {
            for (size_t i = 3; i < p.rgba.size(); i += 4)
                if (p.rgba[i])
                    return true;
            return false;
        }
        static Sheet MakeSheet(const Cloth& cloth, Picture base, const std::vector<std::string>& keys)
        {
            Sheet s;
            s.base = std::move(base);
            for (const Dye& d : cloth.dyes)
            {
                const auto at = std::find(keys.begin(), keys.end(), d.key);
                if (at == keys.end())
                    continue;
                Coat c;
                c.look = int(at - keys.begin()), c.weight = Weight(cloth.texture, d.part, s.base), c.white = White(s.base, c.weight);
                s.coats.push_back(std::move(c));
            }
            return s;
        }

    private:
        static void Put(Bytes& b, uint32_t v) { b.insert(b.end(), { uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v) }); }
        // For the game: "BTTEX1\0\0", the place in the pack and the length (big-endian, 4 bytes each),
        // a sum of what is there on the disc (so that it only goes into the same file), the bytes.
        std::string Bake(Pack& pack, const Cloth& cloth, const Picture* layer, const fs::path& to)
        {
            Texture t;
            if (!pack.Get(cloth.texture, t))
                return std::string("the game's texture ") + cloth.texture + " can't be read";
            std::vector<std::string> keys;
            std::vector<Look> list;
            for (const Dye& d : cloth.dyes)
                keys.push_back(d.key), list.push_back(looks[d.key]);
            const Sheet s = MakeSheet(cloth, t.Decode(), keys);
            const Picture none = layer ? Picture() : Picture(s.base.w, s.base.h);
            if (layer && (layer->w != s.base.w || layer->h != s.base.h))
                return std::string("the paint isn't for this ") + cloth.texture;
            Picture now;
            Bytes record;
            Mix(s.base, layer ? *layer : none, s.coats, list, now);
            if (!t.Repaint(s.base, now, record))
                return std::string("the picture for ") + cloth.texture + " takes too much room";
            Bytes out{ 'B', 'T', 'T', 'E', 'X', '1', 0, 0 };
            Put(out, uint32_t(t.at)), Put(out, uint32_t(record.size())), Put(out, Sum(t.record.data(), t.record.size()));
            out.insert(out.end(), record.begin(), record.end());
            return WriteFile(to, out) ? std::string() : std::string("the folder game\\hdd\\customise can't be written");
        }
        static uint32_t Sum(const uint8_t* p, size_t n)   // FNV-1a, as in blades_custom.cpp
        {
            uint32_t h = 2166136261u;
            for (size_t i = 0; i < n; i++)
                h = (h ^ p[i]) * 16777619u;
            return h;
        }
        fs::path m_folder;
    };
}
