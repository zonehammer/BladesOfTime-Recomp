// Blades of Time's button icons, redrawn for a PlayStation controller or the keyboard and mouse.
// Plain functions with no runtime dependencies but the letters' font (prompts.cpp calls them, and they can be tried on
// the disc's textures without the game).
//
// The icons are in two kinds of texture:
//   the button sheet    ui/hud-skills.ddsx, 1024x1024 8888: menus, HUD, tips and button games
//   the font pages      ui/fonts.*.bin, 1024 wide, 8 bits a pixel: the symbols inside text, which
//                       the game's scripts colour (BladesTextColours in prompts.cpp)
// They are recognised by a hash of the texture as it is in memory. The whole texture is enlarged
// as the GPU would show it, then each icon is taken out and the new one drawn there, so everything
// else stays the game's own. With Xbox prompts nothing is redrawn.
#pragma once
#include "blades_letters.h"
#include "prompt_art.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace blades::icons
{
    using prompt_art::Label;
    using prompt_art::Rgba;
    using prompt_art::Seg;

    enum class Style { Xbox, PlayStation, Keyboard };
    enum class Sym { A, B, X, Y, LB, RB, LT, RT, LStick, RStick, L3, R3, Start, Back, DDown, DUp, DLeft, DRight, DPad,
                     // The sticks pushed one way (or two, or all four): redrawn for the keyboard only.
                     LUp, LDown, LLeft, LRight, LMove, LSides, LUpDown, RLook };

    struct Icon
    {
        Sym sym;
        float x0, y0, x1, y1;   // what the Xbox icon covers in the texture, in pixels (their boxes overlap)
        bool pressed = false;   // shown while held: darker
        float clip[4] = { -1, -1, -1, -1 };   // Fit: the place, when the box above is the drawing's own
    };
    struct Sheet
    {
        const char* name;
        uint64_t hash;
        uint32_t format, w, h;
        bool text;   // one channel, coloured by the text it is in
        std::vector<Icon> icons;
    };

    // What a pad button is on the keyboard / mouse ("A", "LB", "DPAD_UP", "MOVE", "MOVE_LEFT",
    // "LOOK"); false when nothing is bound to it.
    using Keys = std::function<bool(const char*, Label&)>;

    inline const std::vector<Sheet>& Sheets()
    {
        static const std::vector<Sheet> sheets = [] {
            std::vector<Sheet> s;
            s.push_back({ "button sheet", 0xCAD23FEBDCD865A4ull, 6, 1024, 1024, false, {
                { Sym::DPad, 66, 515, 115, 565, false }, { Sym::DDown, 125, 514, 174, 577, false },
                { Sym::DLeft, 217, 516, 280, 565, false }, { Sym::DRight, 960, 528, 1023, 577, false },
                { Sym::DUp, 892, 533, 941, 596, false }, { Sym::LB, 283, 547, 348, 576, false },
                { Sym::LB, 350, 564, 415, 593, true }, { Sym::LStick, 463, 560, 518, 615, false },
                { Sym::LMove, 0, 552, 65, 617, false }, { Sym::LDown, 527, 560, 578, 623, false },
                { Sym::LLeft, 624, 560, 687, 611, false }, { Sym::L3, 694, 560, 749, 623, false },
                { Sym::LRight, 784, 560, 847, 611, false }, { Sym::LSides, 170, 572, 235, 621, false },
                { Sym::LUpDown, 75, 574, 124, 639, false }, { Sym::LUp, 244, 580, 295, 643, false },
                { Sym::LT, 958, 587, 988, 648, false }, { Sym::LT, 314, 598, 344, 659, true },
                { Sym::RB, 364, 616, 429, 645, false }, { Sym::RB, 848, 619, 913, 648, true },
                { Sym::RStick, 580, 617, 635, 672, false }, { Sym::RLook, 0, 619, 65, 684, false },
                { Sym::RLook, 754, 620, 805, 683, false }, { Sym::RLook, 432, 624, 495, 675, false },
                { Sym::R3, 129, 622, 184, 685, false }, { Sym::RLook, 642, 631, 705, 682, false },
                { Sym::RLook, 498, 633, 563, 682, false }, { Sym::RLook, 194, 639, 243, 704, false },
                { Sym::RLook, 253, 646, 304, 709, false }, { Sym::RT, 915, 653, 945, 714, false },
                { Sym::RT, 965, 653, 995, 714, true }, { Sym::Y, 266, 833, 307, 874, false },
                { Sym::Y, 311, 833, 352, 874, true }, { Sym::A, 356, 833, 397, 874, false },
                { Sym::A, 401, 833, 442, 874, true }, { Sym::B, 446, 833, 487, 874, false },
                { Sym::Back, 492, 836, 531, 872, false }, { Sym::Back, 807, 842, 846, 878, true },
                { Sym::B, 851, 841, 892, 882, true }, { Sym::Start, 113, 841, 153, 878, false },
                { Sym::Start, 158, 842, 198, 879, true }, { Sym::X, 896, 843, 937, 884, false },
                { Sym::X, 941, 843, 982, 884, true } } });
            s.push_back({ "text symbols (720)", 0x7895C893FC950CA5ull, 2, 1024, 1248, true, {
                { Sym::Back, 521, 849, 539, 870 }, { Sym::Start, 501, 848, 520, 869 }, { Sym::A, 491, 890, 509, 908 },
                { Sym::B, 510, 890, 528, 908 }, { Sym::X, 529, 890, 547, 908 }, { Sym::Y, 548, 890, 566, 908 },
                { Sym::LT, 681, 849, 698, 869 }, { Sym::RT, 699, 848, 716, 868 }, { Sym::LB, 310, 978, 331, 992 },
                { Sym::RB, 288, 980, 309, 994 }, { Sym::R3, 874, 847, 897, 866 }, { Sym::L3, 898, 846, 921, 865 },
                { Sym::LStick, 194, 875, 217, 893 }, { Sym::DUp, 699, 870, 713, 889 },
                { Sym::DRight, 146, 980, 164, 994 }, { Sym::DDown, 684, 870, 698, 889 },
                { Sym::DLeft, 184, 980, 203, 994 }, { Sym::LT, 717, 848, 734, 868 }, { Sym::RT, 735, 848, 752, 868 },
                { Sym::LB, 266, 980, 287, 994 }, { Sym::RB, 244, 980, 265, 994 }, { Sym::Back, 704, 207, 735, 242 },
                { Sym::Start, 610, 208, 640, 243 }, { Sym::A, 435, 584, 466, 614 }, { Sym::B, 531, 584, 561, 614 },
                { Sym::X, 785, 547, 816, 578 }, { Sym::Y, 467, 584, 498, 614 }, { Sym::LT, 569, 280, 597, 314 },
                { Sym::RT, 540, 280, 568, 314 }, { Sym::LB, 393, 802, 427, 825 }, { Sym::RB, 286, 803, 321, 826 },
                { Sym::R3, 851, 514, 889, 545 }, { Sym::L3, 890, 514, 927, 545 }, { Sym::LStick, 251, 587, 288, 617 },
                { Sym::DUp, 941, 578, 964, 608 }, { Sym::DRight, 618, 802, 648, 825 },
                { Sym::DDown, 965, 578, 988, 608 }, { Sym::DLeft, 649, 801, 679, 824 },
                { Sym::LT, 511, 280, 539, 314 }, { Sym::RT, 482, 281, 510, 315 }, { Sym::LB, 428, 802, 462, 825 },
                { Sym::RB, 322, 803, 357, 826 } } });
            s.push_back({ "text symbols (960)", 0x12F6B9205F089138ull, 2, 1024, 2112, true, {
                { Sym::Back, 818, 1441, 844, 1469 }, { Sym::Start, 845, 1442, 871, 1470 },
                { Sym::A, 763, 1499, 788, 1523 }, { Sym::B, 307, 1476, 332, 1501 }, { Sym::X, 281, 1476, 306, 1501 },
                { Sym::Y, 255, 1477, 280, 1502 }, { Sym::LT, 977, 1470, 999, 1497 },
                { Sym::RT, 998, 1440, 1021, 1467 }, { Sym::LB, 819, 1642, 847, 1661 },
                { Sym::RB, 848, 1642, 876, 1661 }, { Sym::R3, 876, 1471, 907, 1497 },
                { Sym::L3, 844, 1471, 875, 1497 }, { Sym::LStick, 540, 1475, 571, 1500 },
                { Sym::DUp, 694, 1525, 713, 1549 }, { Sym::DRight, 820, 1662, 844, 1681 },
                { Sym::DDown, 52, 1477, 71, 1502 }, { Sym::DLeft, 920, 1662, 945, 1681 },
                { Sym::LT, 954, 1471, 976, 1498 }, { Sym::RT, 1000, 1468, 1023, 1495 },
                { Sym::LB, 877, 1642, 905, 1661 }, { Sym::RB, 906, 1642, 934, 1661 }, { Sym::Back, 97, 334, 138, 382 },
                { Sym::Start, 139, 334, 180, 382 }, { Sym::A, 854, 865, 895, 906 }, { Sym::B, 896, 865, 937, 906 },
                { Sym::X, 938, 865, 979, 906 }, { Sym::Y, 980, 864, 1021, 905 }, { Sym::LT, 143, 383, 181, 428 },
                { Sym::RT, 76, 430, 113, 475 }, { Sym::LB, 159, 1254, 205, 1286 }, { Sym::RB, 206, 1254, 252, 1286 },
                { Sym::R3, 643, 694, 694, 736 }, { Sym::L3, 695, 693, 746, 735 }, { Sym::LStick, 466, 868, 517, 909 },
                { Sym::DUp, 348, 954, 378, 995 }, { Sym::DRight, 354, 1352, 394, 1383 },
                { Sym::DDown, 177, 997, 207, 1037 }, { Sym::DLeft, 313, 1352, 353, 1383 },
                { Sym::LT, 104, 383, 142, 428 }, { Sym::RT, 114, 429, 151, 474 }, { Sym::LB, 253, 1253, 299, 1285 },
                { Sym::RB, 300, 1253, 346, 1285 } } });
            s.push_back({ "text symbols (1080)", 0x65D7DB687796A7C1ull, 2, 1024, 2656, true, {
                { Sym::Back, 607, 1827, 634, 1859 }, { Sym::Start, 578, 1827, 606, 1859 },
                { Sym::A, 854, 1891, 881, 1918 }, { Sym::B, 768, 1891, 796, 1918 }, { Sym::X, 882, 1891, 909, 1918 },
                { Sym::Y, 910, 1891, 937, 1918 }, { Sym::LT, 573, 1860, 599, 1890 }, { Sym::RT, 520, 1860, 545, 1890 },
                { Sym::LB, 232, 2076, 263, 2098 }, { Sym::RB, 200, 2076, 231, 2098 },
                { Sym::R3, 354, 1862, 388, 1891 }, { Sym::L3, 319, 1862, 353, 1891 },
                { Sym::LStick, 156, 1862, 190, 1890 }, { Sym::DUp, 338, 1920, 358, 1947 },
                { Sym::DRight, 763, 2146, 790, 2167 }, { Sym::DDown, 71, 1891, 91, 1919 },
                { Sym::DLeft, 791, 2146, 818, 2167 }, { Sym::LT, 546, 1860, 572, 1890 },
                { Sym::RT, 494, 1860, 519, 1890 }, { Sym::LB, 168, 2076, 199, 2098 },
                { Sym::RB, 136, 2076, 167, 2098 }, { Sym::Back, 288, 436, 334, 488 },
                { Sym::Start, 241, 437, 287, 489 }, { Sym::A, 566, 1234, 611, 1279 }, { Sym::B, 520, 1234, 565, 1279 },
                { Sym::X, 474, 1234, 519, 1279 }, { Sym::Y, 428, 1234, 473, 1279 }, { Sym::LT, 765, 640, 807, 690 },
                { Sym::RT, 722, 640, 764, 690 }, { Sym::LB, 804, 1721, 856, 1756 }, { Sym::RB, 751, 1721, 803, 1756 },
                { Sym::R3, 269, 1044, 325, 1091 }, { Sym::L3, 326, 1044, 383, 1091 },
                { Sym::LStick, 898, 1136, 955, 1182 }, { Sym::DUp, 781, 1278, 815, 1323 },
                { Sym::DRight, 834, 1757, 879, 1791 }, { Sym::DDown, 816, 1276, 850, 1321 },
                { Sym::DLeft, 880, 1757, 925, 1791 }, { Sym::LT, 679, 640, 721, 690 }, { Sym::RT, 636, 641, 678, 691 },
                { Sym::LB, 698, 1721, 750, 1756 }, { Sym::RB, 645, 1721, 697, 1756 } } });
            return s;
        }();
        return sheets;
    }
    inline const Sheet* Find(uint32_t format, uint32_t w, uint32_t h, uint64_t hash)
    {
        for (auto& s : Sheets())
            if (s.hash == hash && s.format == format && s.w == w && s.h == h)
                return &s;
        return nullptr;
    }
    inline bool SizeOfASheet(uint32_t format, uint32_t w, uint32_t h)
    {
        for (auto& s : Sheets())
            if (s.format == format && s.w == w && s.h == h)
                return true;
        return false;
    }

    struct Canvas
    {
        int w = 0, h = 0;
        float s = 1;   // canvas pixels per texture pixel
        std::vector<uint8_t> px;
    };

    // The guest texture as the GPU's own filter would enlarge it. sharp: texel by texel. The
    // game draws its text that way, and its letters touch: smoothed, each would show a line
    // of the next one.
    inline Canvas Enlarge(const std::vector<Rgba>& src, int w, int h, int scale, bool sharp)
    {
        Canvas c{ w * scale, h * scale, float(scale), {} };
        c.px.resize(size_t(c.w) * c.h * 4);
        if (sharp)
        {
            for (int y = 0; y < c.h; y++)
                for (int x = 0; x < c.w; x++)
                {
                    const Rgba& p = src[size_t(y / scale) * w + x / scale];
                    uint8_t* o = &c.px[(size_t(y) * c.w + x) * 4];
                    o[0] = p.r, o[1] = p.g, o[2] = p.b, o[3] = p.a;
                }
            return c;
        }
        for (int y = 0; y < c.h; y++)
        {
            const float fy = (y + 0.5f) / scale - 0.5f;
            const int y0 = int(std::floor(fy));
            const float ty = fy - y0;
            const Rgba *up = &src[size_t(std::clamp(y0, 0, h - 1)) * w], *down = &src[size_t(std::clamp(y0 + 1, 0, h - 1)) * w];
            for (int x = 0; x < c.w; x++)
            {
                const float fx = (x + 0.5f) / scale - 0.5f;
                const int x0 = int(std::floor(fx)), l = std::clamp(x0, 0, w - 1), r = std::clamp(x0 + 1, 0, w - 1);
                const float tx = fx - x0;
                auto mix = [&](uint8_t a, uint8_t b, uint8_t d, uint8_t e) {
                    return uint8_t((a * (1 - tx) + b * tx) * (1 - ty) + (d * (1 - tx) + e * tx) * ty + 0.5f);
                };
                uint8_t* o = &c.px[(size_t(y) * c.w + x) * 4];
                o[0] = mix(up[l].r, up[r].r, down[l].r, down[r].r);
                o[1] = mix(up[l].g, up[r].g, down[l].g, down[r].g);
                o[2] = mix(up[l].b, up[r].b, down[l].b, down[r].b);
                o[3] = mix(up[l].a, up[r].a, down[l].a, down[r].a);
            }
        }
        return c;
    }

    // ---- Drawing: a function gives the colour at a point; its unit is 1/32 of the icon's
    // half height, (0, 0) its middle ----
    struct Ink
    {
        float r = 0, g = 0, b = 0, a = 0;
        void Over(float r_, float g_, float b_, float a_)
        {
            const float oa = a_ + a * (1 - a_);
            if (oa <= 0)
                return;
            r = (r_ * a_ + r * a * (1 - a_)) / oa;
            g = (g_ * a_ + g * a * (1 - a_)) / oa;
            b = (b_ * a_ + b * a * (1 - a_)) / oa;
            a = oa;
        }
        void Cut() { a = 0; }
    };
    template <typename F>
    void Paint(Canvas& c, const Icon& icon, float stretch, F&& shade)
    {
        const float cx = (icon.x0 + icon.x1) / 2 * c.s, cy = (icon.y0 + icon.y1) / 2 * c.s, unit = (icon.y1 - icon.y0) / 2 * c.s / 32, ux = unit * stretch;
        const float* k = icon.clip;
        for (int y = std::max(0, int(k[1] * c.s)); y < std::min(c.h, int(std::ceil(k[3] * c.s))); y++)
            for (int x = std::max(0, int(k[0] * c.s)); x < std::min(c.w, int(std::ceil(k[2] * c.s))); x++)
            {
                float sum[4] = {};
                for (int j = 0; j < 3; j++)
                    for (int i = 0; i < 3; i++)
                    {
                        const Ink p = shade((x + (i + 0.5f) / 3 - cx) / ux, (y + (j + 0.5f) / 3 - cy) / unit);
                        const float a = std::clamp(p.a, 0.0f, 1.0f);
                        sum[0] += p.r * a, sum[1] += p.g * a, sum[2] += p.b * a, sum[3] += a;
                    }
                if (sum[3] <= 0)
                    continue;
                uint8_t* d = &c.px[(size_t(y) * c.w + x) * 4];
                const float a = sum[3] / 9, da = d[3] / 255.0f, oa = a + da * (1 - a);
                for (int k = 0; k < 3; k++)
                    d[k] = uint8_t(std::clamp((sum[k] / 9 + d[k] * da * (1 - a)) / oa + 0.5f, 0.0f, 255.0f));
                d[3] = uint8_t(std::min(255.0f, oa * 255 + 0.5f));
            }
    }
    // edge: how far outside its box the old icon's soft edge reaches, in texture pixels.
    inline void Clear(Canvas& c, const Icon& box, float edge = 0)
    {
        const Icon icon{ box.sym, box.x0 - edge, box.y0 - edge, box.x1 + edge, box.y1 + edge };
        for (int y = std::max(0, int(icon.y0 * c.s)); y < std::min(c.h, int(std::ceil(icon.y1 * c.s))); y++)
            for (int x = std::max(0, int(icon.x0 * c.s)); x < std::min(c.w, int(std::ceil(icon.x1 * c.s))); x++)
                std::fill_n(&c.px[(size_t(y) * c.w + x) * 4], 4, uint8_t(0));
    }

    // Distance to a box with rounded corners (negative inside); left and right top corners
    // have their own radius.
    inline float BoxDist(float x, float y, float x0, float y0, float x1, float y1, float r, float tl = -1, float tr = -1)
    {
        const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        if (y < cy && x < cx && tl >= 0) r = tl;
        if (y < cy && x >= cx && tr >= 0) r = tr;
        const float qx = std::fabs(x - cx) - (x1 - x0) / 2 + r, qy = std::fabs(y - cy) - (y1 - y0) / 2 + r;
        const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
        return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
    }

    // A shape made of strokes, filled boxes and a ring. nib: letters as a broad pen writes them,
    // upright strokes thick and level ones thin. blade: strokes that end in a point.
    struct Mark
    {
        std::vector<Seg> segs;
        std::vector<prompt_art::Box> fills;
        float width = 6, ring = 0;
        bool nib = false, blade = false;
        float grow = 0;             // letters: this much heavier
        std::vector<float> field;   // letters: their distances, at kField x kField points from -kReach to kReach
        static constexpr int kField = 192;
        static constexpr float kReach = 34;
        float Dist(float x, float y) const
        {
            if (!field.empty())
            {
                const float k = (kField - 1) / (2 * kReach), fx = std::clamp((x + kReach) * k, 0.0f, kField - 1.001f), fy = std::clamp((y + kReach) * k, 0.0f, kField - 1.001f);
                const int i = int(fx), j = int(fy);
                const float u = fx - i, v = fy - j, *f = &field[size_t(j) * kField + i];
                return (f[0] * (1 - u) + f[1] * u) * (1 - v) + (f[kField] * (1 - u) + f[kField + 1] * u) * v - grow;
            }
            float d = 1e9f;
            for (auto& s : segs)
            {
                float half = width / 2;
                const float dx = s.x1 - s.x0, dy = s.y1 - s.y0, len = std::sqrt(dx * dx + dy * dy);
                if (nib && len > 0)
                    half *= 0.52f + 0.68f * std::fabs(dy) / len;
                if (blade && len > 0)
                {
                    const float t = std::clamp(((x - s.x0) * dx + (y - s.y0) * dy) / (len * len), 0.0f, 1.0f), e = std::fabs(2 * t - 1);
                    half *= 1.22f * (1 - e * e * e);
                }
                d = std::min(d, prompt_art::SegDist(x, y, s) - half);
            }
            for (auto& f : fills)
                d = std::min(d, BoxDist(x, y, f.x0, f.y0, f.x1, f.y1, 0));
            if (ring > 0)   // thick at the lower left, thin at the upper right
            {
                const float r = std::sqrt(x * x + y * y), lean = r > 0 ? (y - x) / r * 0.7071f : 0;
                d = std::min(d, std::fabs(r - ring) - width / 2 * (blade ? 0.95f + 0.38f * lean : 1.0f));
            }
            return d;
        }
        void Outline(const std::vector<Seg>& lines)
        {
            field.resize(size_t(kField) * kField);
            for (int j = 0; j < kField; j++)
                for (int i = 0; i < kField; i++)
                {
                    const float x = (2.0f * i / (kField - 1) - 1) * kReach, y = (2.0f * j / (kField - 1) - 1) * kReach;
                    float d = 1e9f;
                    int turns = 0;
                    for (auto& s : lines)
                    {
                        d = std::min(d, prompt_art::SegDist(x, y, s));
                        if ((s.y0 <= y) != (s.y1 <= y) && s.x0 + (y - s.y0) / (s.y1 - s.y0) * (s.x1 - s.x0) > x)
                            turns += s.y1 > s.y0 ? 1 : -1;
                    }
                    field[size_t(j) * kField + i] = turns ? -d : d;
                }
        }
    };
    inline int Face(Sym s) { return s == Sym::A ? 0 : s == Sym::B ? 1 : s == Sym::X ? 2 : 3; }
    inline Mark Words(const Label& label, float w, float h, float cx = 0, float cy = 0)
    {
        Mark m;
        prompt_art::LabelStrokes(label, cx, cy, w, h, m.segs, m.fills, m.width);
        if (label.kind == Label::Kind::Mouse)
            return m;
        if (const auto lines = letters::Word(label.text, cx, cy, w, h * 0.80f); !lines.empty())
        {
            m.Outline(lines);
            m.width = 0;
            return m;
        }
        // The game's lettering has feet: a short level stroke where an upright one ends.
        m.nib = true;
        const std::vector<Seg> plain = m.segs;
        auto free = [&](float x, float y) {
            int n = 0;
            for (auto& s : plain)
                n += std::hypot(s.x0 - x, s.y0 - y) < 0.05f || std::hypot(s.x1 - x, s.y1 - y) < 0.05f;
            return n < 2;
        };
        const float foot = m.width * 0.95f;
        for (auto& s : plain)
        {
            const float dx = std::fabs(s.x1 - s.x0), dy = std::fabs(s.y1 - s.y0);
            if (dy < dx * 1.2f || dy < m.width)
                continue;
            if (free(s.x0, s.y0))
                m.segs.push_back({ s.x0 - foot, s.y0, s.x0 + foot, s.y0 });
            if (free(s.x1, s.y1))
                m.segs.push_back({ s.x1 - foot, s.y1, s.x1 + foot, s.y1 });
        }
        return m;
    }
    inline Mark Words(const char* text, float w, float h, float cx = 0, float cy = 0)
    {
        Label l;
        l.text = text;
        return Words(l, w, h, cx, cy);
    }

    // ---- The buttons, as the game's health gauge is made: a bevelled rim of dark steel, lit
    // from the upper left, round a face of dark stone, with the sign inlaid in it ----
    inline const float* SignColour(Sym sym)   // cross, circle, square, triangle
    {
        static const float k[4][3] = { { 104, 160, 226 }, { 222, 62, 52 }, { 214, 112, 172 }, { 74, 190, 134 } };
        return k[Face(sym)];
    }
    inline Mark Sign(Sym sym, float size)   // forged, their points crossing at the corners
    {
        Mark m;
        m.width = size * 0.34f;
        m.blade = true;
        const float k = size * 0.86f, o = size * 0.66f, far = size * 0.98f;
        switch (Face(sym))
        {
        case 0: m.segs = { { -k, -k, k, k }, { -k, k, k, -k } }; break;
        case 1: m.ring = size * 0.80f; break;
        case 2: m.segs = { { -far, -o, far, -o }, { o, -far, o, far }, { far, o, -far, o }, { -o, far, -o, -far } }; break;
        default:
        {
            const float px[3] = { 0, size * 0.86f, -size * 0.86f }, py[3] = { -size * 0.86f, size * 0.62f, size * 0.62f };
            for (int i = 0; i < 3; i++)
            {
                const int j = (i + 1) % 3;
                const float ex = (px[j] - px[i]) * 0.14f, ey = (py[j] - py[i]) * 0.14f;
                m.segs.push_back({ px[i] - ex, py[i] - ey, px[j] + ex, py[j] + ey });
            }
        }
        }
        return m;
    }
    inline float Grain(float x, float y)   // smooth noise, 0 to 1
    {
        auto at = [](int i, int j) {
            uint32_t n = uint32_t(i) * 374761393u + uint32_t(j) * 668265263u;
            n = (n ^ (n >> 13)) * 1274126177u;
            return float((n ^ (n >> 16)) & 1023) / 1023;
        };
        const int i = int(std::floor(x)), j = int(std::floor(y));
        float u = x - i, v = y - j;
        u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
        return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v;
    }
    // dist(x, y): the distance to the button's edge (negative inside). notches: cuts in a round rim.
    template <typename D>
    Ink Forged(float x, float y, D&& dist, float size, const Mark& mark, const float* colour, float rim, bool notches)
    {
        Ink p;
        const float d = dist(x, y);
        if (d > 0)
            return p;
        p.Over(5, 6, 8, 1);
        if (d > -1.3f)
            return p;
        const float in = -1.3f - rim, grain = Grain(x * 0.42f + 40, y * 0.42f + 40) * 0.6f + Grain(x * 1.1f + 90, y * 1.1f + 90) * 0.4f;
        if (d > in)
        {
            const float nx = dist(x + 0.4f, y) - dist(x - 0.4f, y), ny = dist(x, y + 0.4f) - dist(x, y - 0.4f), n = std::max(std::hypot(nx, ny), 0.001f);
            const float lit = (-nx * 0.6f - ny * 0.8f) / n * (d > in * 0.55f ? 1.0f : -0.85f);   // the outer slope, then the inner
            float v = std::clamp(0.62f + 0.55f * lit, 0.12f, 1.2f) * (0.78f + 0.4f * grain);
            if (notches)
            {
                const float a = std::atan2(y, x) * 4 / 3.14159265f, off = std::fabs(a - std::round(a)) * 3.14159265f / 4 * size;
                if (off < 1.5f)
                    v *= 0.3f;
            }
            p.Over(136 * v, 146 * v, 162 * v, 1);
            return p;
        }
        if (d > in - 1.1f)
            return p;
        const float up = std::clamp(0.5f - y / size * 0.5f, 0.0f, 1.0f), edge = std::clamp((in - d) / 6, 0.35f, 1.0f);
        const float v = (20 + 24 * up) * edge * (0.62f + 0.76f * grain);
        p.Over(v, v * 1.05f, v * 1.18f, 1);
        const float m = mark.Dist(x, y);
        if (m < 1.5f)
            p.Over(0, 0, 0, 0.8f);
        if (m < 0)
        {
            const float slope = std::clamp((mark.Dist(x + 0.7f, y + 0.9f) - m) * 0.9f, -1.0f, 1.0f);   // lit along its upper left edges
            const float k = (0.92f - 0.20f * slope) * (0.90f + 0.18f * up) * (0.90f + 0.18f * grain), white = std::max(0.0f, -slope) * 34;
            p.Over(std::min(255.0f, colour[0] * k + white), std::min(255.0f, colour[1] * k + white), std::min(255.0f, colour[2] * k + white), 1);
        }
        return p;
    }
    inline Ink FaceButton(float x, float y, const Mark& mark, Sym sym, float rim)
    {
        return Forged(x, y, [](float a, float b) { return std::sqrt(a * a + b * b) - 31.6f; }, 31.6f, mark, SignColour(sym), rim, true);
    }
    // A symbol inside text: one colour, so only its outline and its sign.
    template <typename D>
    Ink Drawn(float x, float y, D&& dist, const Mark& mark, float line)
    {
        Ink p;
        const float d = dist(x, y);
        if (d < 0 && (d > -line || mark.Dist(x, y) < 0))
            p.Over(255, 255, 255, 1);
        return p;
    }

    // A box with its corners cut off.
    inline float PlateDist(float x, float y, float hx, float hy, float cut)
    {
        const float ax = std::fabs(x), ay = std::fabs(y);
        return std::max(std::max(ax - hx, ay - hy), (ax + ay - hx - hy + cut) * 0.7071f);
    }
    inline constexpr float kLetters[3] = { 226, 212, 178 };   // the colour of old ivory, as the game's text

    // A key (or the mouse): a steel plate with its name. text: its outline and its name only.
    inline Ink Cap(float x, float y, const Label& label, const Mark& mark, bool text)
    {
        Ink p;
        if (label.kind == Label::Kind::Mouse)
        {
            auto body = [](float a, float b) { return BoxDist(a, b, -20, -30, 20, 30, 18); };
            const float d = body(x, y), lines = std::min(BoxDist(x, y, -20, -4.2f, 20, -1.6f, 0), y < -3 ? std::fabs(x) - 1.3f : 1e9f);
            const bool button = y < -4 && ((label.mouseButton == 0 && x < 0) || (label.mouseButton == 1 && x > 0));
            const bool wheel = BoxDist(x, y, -4.5f, -22, 4.5f, -9, 4) < 0, lit = button || (wheel && label.mouseButton == 2);
            if (text)
            {
                if (d < 0 && (d > -3.6f || lines < 0.4f || lit))
                    p.Over(255, 255, 255, 1);
                return p;
            }
            p = Forged(x, y, body, 30, Mark{ {}, {}, 0, 0 }, nullptr, 4.4f, false);
            if (d < -5.0f && lines < 0)
                p.Over(0, 0, 0, 0.9f);
            else if (d < -6.8f && lit)   // the button meant glows as the game's embers do
            {
                const float k = 0.75f + 0.3f * std::clamp(-y / 30, 0.0f, 1.0f);
                p.Over(236 * k, 138 * k, 44 * k, 1);
            }
            return p;
        }
        const float hx = label.text.size() > 1 ? 31.0f : 27.0f, hy = label.text.size() > 2 ? 22.0f : 27.0f;
        auto plate = [&](float a, float b) { return PlateDist(a, b, hx, hy, 8); };
        return text ? Drawn(x, y, plate, mark, 3.4f) : Forged(x, y, plate, 27, mark, kLetters, 4.4f, false);
    }
    inline Mark CapWords(const Label& label)
    {
        if (label.kind == Label::Kind::Mouse)
            return {};
        const size_t n = label.text.size();
        Mark m = Words(label, n > 1 ? 50.0f : 44.0f, n > 1 ? 42.0f : 46.0f);
        m.width *= n > 2 ? 1.25f : 1.1f;
        m.grow = n > 2 ? 0.5f : 0.0f;
        return m;
    }

    // The square a drawing's 64 units fill, so that one reaching halfW and halfH units from its
    // middle just fits the icon's place.
    inline Icon Fit(const Icon& icon, float halfW, float halfH)
    {
        const float unit = std::min((icon.x1 - icon.x0) / 2 / halfW, (icon.y1 - icon.y0) / 2 / halfH);
        const float cx = (icon.x0 + icon.x1) / 2, cy = (icon.y0 + icon.y1) / 2, r = unit * 32;
        return { icon.sym, cx - r, cy - r, cx + r, cy + r, icon.pressed, { icon.x0, icon.y0, icon.x1, icon.y1 } };
    }

    inline const char* PadName(Sym s)
    {
        static const char* k[] = { "A", "B", "X", "Y", "LB", "RB", "LT", "RT", "MOVE", "LOOK", "LTHUMB", "RTHUMB", "START", "BACK",
                                   "DPAD_DOWN", "DPAD_UP", "DPAD_LEFT", "DPAD_RIGHT", "DPAD",
                                   "MOVE_UP", "MOVE_DOWN", "MOVE_LEFT", "MOVE_RIGHT", "MOVE", "MOVE_SIDES", "MOVE_UPDOWN", "LOOK" };
        return k[int(s)];
    }

    // One icon in the wanted style. Left as it is when the style has nothing else for it.
    inline void Draw(Canvas& c, const Icon& icon, Style style, const Keys& keys, bool text)
    {
        const float line = 3.6f, bold = text ? 1.25f : 1.12f;   // line: the outline, in text
        const Sym sym = icon.sym;
        if (style == Style::Keyboard)
        {
            Label label;
            if (sym != Sym::DPad && !keys(PadName(sym), label))
                return;
            Clear(c, icon);
            if (sym == Sym::DPad)   // four arrow keys
            {
                Paint(c, Fit(icon, 32, 32), 1, [&](float x, float y) {
                    Ink p;
                    static const float at[4][2] = { { 0, -11 }, { 0, 11 }, { -21, 11 }, { 21, 11 } };
                    static const float to[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };
                    for (int i = 0; i < 4; i++)
                    {
                        const float dx = x - at[i][0], dy = y - at[i][1];
                        const float d = PlateDist(dx, dy, 10, 10, 3);
                        if (d > 0)
                            continue;
                        const float along = dx * to[i][0] + dy * to[i][1], side = std::fabs(dx * to[i][1] - dy * to[i][0]);
                        const bool arrow = along > -3.5f && along < 4.5f && side < (4.5f - along) * 0.75f;
                        if (text ? arrow || d > -1.6f : arrow)
                            p.Over(kLetters[0], kLetters[1], kLetters[2], 1);
                        else if (!text)
                            p = Forged(dx * 2, dy * 2, [](float a, float b) { return PlateDist(a, b, 20, 20, 6); }, 20, Mark{ {}, {}, 0, 0 }, nullptr, 3.4f, false);
                    }
                    return p;
                });
                return;
            }
            const Mark m = CapWords(label);
            const bool mouse = label.kind == Label::Kind::Mouse;
            // A key has corners where a stick or the D-pad has none, and the next icon may be there.
            const float k = !text && sym >= Sym::LStick && sym != Sym::Start && sym != Sym::Back ? 1.22f : 1.0f;
            const Icon box = mouse ? Fit(icon, 22, 32) : label.text.size() > 2 ? Fit(icon, 32 * k, 23 * k) : label.text.size() > 1 ? Fit(icon, 32 * k, 28 * k) : Fit(icon, 28 * k, 28 * k);
            Paint(c, box, 1, [&](float x, float y) { return Cap(x, y, label, m, text); });
            return;
        }
        if (sym <= Sym::Y)
        {
            Mark m = Sign(sym, text ? 18.5f : 17.5f);
            m.width *= text ? 1.15f : 1.0f;
            Clear(c, icon);
            Paint(c, Fit(icon, 32.5f, 32.5f), 1, [&](float x, float y) {
                return text ? Drawn(x, y, [](float a, float b) { return std::sqrt(a * a + b * b) - 31.6f; }, m, line) : FaceButton(x, y, m, sym, 5.2f);
            });
            return;
        }
        if (sym == Sym::LB || sym == Sym::RB || sym == Sym::LT || sym == Sym::RT)
        {
            const bool left = sym == Sym::LB || sym == Sym::LT, bumper = sym == Sym::LB || sym == Sym::RB;
            const char* name = sym == Sym::LB ? "L1" : sym == Sym::RB ? "R1" : sym == Sym::LT ? "L2" : "R2";
            Mark m = bumper ? Words(name, text ? 40.0f : 36.0f, 27, 0, 0) : Words(name, 28, 32, 0, 2);
            m.width *= bold;
            Clear(c, icon);
            const float wide = text ? 30.0f : 43.0f;   // the sheet's shoulder buttons are long ones
            const float tall = text ? 28.0f : 44.0f;   // and its triggers tall
            const Icon box = bumper ? Fit(icon, wide + 1, 20) : Fit(icon, 24, tall + 1);
            // A plate with one long cut corner, as the end of the gauge has.
            auto plate = [&](float x, float y) {
                const float out = left ? -x : x, hx = bumper ? wide : 23.0f, hy = bumper ? 19.0f : tall, big = bumper ? 17.0f : 15.0f;
                return std::max(PlateDist(x, y, hx, hy, 5), (out - y - hx - hy + big) * 0.7071f);
            };
            Paint(c, box, 1, [&](float x, float y) {
                return text ? Drawn(x, y, plate, m, line) : Forged(x, y, plate, bumper ? 19 : tall, m, kLetters, 4.2f, false);
            });
            return;
        }
        if (sym == Sym::Start || sym == Sym::Back)   // Options: three lines. Create / Share: three rays
        {
            Mark m;
            m.width = 3.6f * bold;
            if (sym == Sym::Start)
                m.segs = { { -9, -7, 9, -7 }, { -9, 0, 9, 0 }, { -9, 7, 9, 7 } };
            else
                m.segs = { { -12, -3, -7, 8 }, { 0, -8, 0, 8 }, { 12, -3, 7, 8 } };
            Clear(c, icon);
            Paint(c, Fit(icon, 28, 18), 1, [&](float x, float y) { 
                auto plate = [](float a, float b) { return PlateDist(a, b, 27, 17, 14); };
                return text ? Drawn(x, y, plate, m, line) : Forged(x, y, plate, 17, m, kLetters, 3.6f, false);
            });
            return;
        }
        if (sym == Sym::LStick || sym == Sym::RStick || sym == Sym::L3 || sym == Sym::R3)
        {
            // The stick from above: its rim, the hollow top, its name. Pressed in: arrows at it.
            const bool press = sym == Sym::L3 || sym == Sym::R3;
            Mark m = Words(sym == Sym::LStick ? "L" : sym == Sym::RStick ? "R" : sym == Sym::L3 ? "L3" : "R3", press ? 31.0f : 26.0f, press ? 24.0f : text ? 30.0f : 26.0f);
            m.width *= bold;
            Clear(c, icon);
            Paint(c, press ? Fit(icon, 32.5f, 36) : Fit(icon, 32.5f, 32.5f), 1, [&](float x, float y) {
                const float d = std::sqrt(x * x + y * y);
                auto disc = [](float a, float b) { return std::sqrt(a * a + b * b) - 31.6f; };
                const bool arrow = press && std::fabs(x) < 8.5f - std::fabs(std::fabs(y) - 31) * 1.3f && std::fabs(y) > 25;
                Ink p = text ? Drawn(x, y, disc, m, line) : Forged(x, y, disc, 31.6f, m, kLetters, 5.2f, !press);
                if (!text && d < 23.6f && d > 22.2f)   // the hollow in its top
                    p.Over(0, 0, 0, 0.7f);
                if (arrow)
                    p.Over(kLetters[0], kLetters[1], kLetters[2], 1);
                return p;
            });
            return;
        }
        if (sym < Sym::DDown || sym > Sym::DPad)
            return;   // a stick pushed one way: "L" and "R" are right for both controllers
        // The D-pad: four separate buttons pointing at the middle; the one meant is lit.
        const int lit = sym == Sym::DUp ? 0 : sym == Sym::DRight ? 1 : sym == Sym::DDown ? 2 : sym == Sym::DLeft ? 3 : -1;
        Clear(c, icon);
        Paint(c, Fit(icon, 32.5f, 32.5f), 1, [&](float x, float y) {
            Ink p;
            for (int i = 0; i < 4; i++)
            {
                // Turned so that this one points up: u across, v outwards from the middle.
                const float u = i == 0 ? x : i == 1 ? y : i == 2 ? -x : -y, v = i == 0 ? -y : i == 1 ? x : i == 2 ? y : -x;
                auto arm = [](float a, float b) { return std::max(PlateDist(a, b - 17, 10.5f, 14, 4), (std::fabs(a) - (b - 3)) * 0.7071f); };
                if (arm(u, v) > 0)
                    continue;
                // (Lit from above whichever way it points: the shape is turned, not the light.)
                auto turned = [&](float a, float b) { return arm(i == 0 ? a : i == 1 ? b : i == 2 ? -a : -b, i == 0 ? -b : i == 1 ? a : i == 2 ? b : -a); };
                p = text ? Drawn(x, y, turned, Mark{ {}, {}, 0, 0 }, 3.0f) : Forged(x, y, turned, 30, Mark{ {}, {}, 0, 0 }, nullptr, 3.0f, false);
                if (lit == i && arm(u, v) < (text ? 0.0f : -4.4f))
                    p.Over(kLetters[0], kLetters[1], kLetters[2], 1);
            }
            return p;
        });
    }

    // A button for the F1 menu, h pixels high: "X" (cross), "O" (circle), "A", "B", or a plate with
    // its name ("L1", "LB", "F1").
    inline Canvas ForMenu(const char* name, int h)
    {
        const bool round = !name[1];
        Canvas c{ round ? h : h * 3 / 2, h, 1, {} };
        c.px.resize(size_t(c.w) * c.h * 4);
        const Icon icon{ Sym::A, 0, 0, float(c.w), float(c.h) };
        if (round)
        {
            const Sym sym = *name == 'O' || *name == 'B' ? Sym::B : *name == 'A' ? Sym::Y : Sym::A;   // (the sign's colour: A is green)
            const Mark m = *name == 'X' || *name == 'O' ? Sign(sym, 17.5f) : Words(name, 34, 44);
            Paint(c, Fit(icon, 32, 32), 1, [&](float x, float y) { return FaceButton(x, y, m, sym, 5.2f); });
            return c;
        }
        const Mark m = Words(name, 36, 29);
        Paint(c, Fit(icon, 33, 22), 1, [&](float x, float y) {
            return Forged(x, y, [](float a, float b) { return PlateDist(a, b, 32, 21, 8); }, 21, m, kLetters, 4.4f, false);
        });
        return c;
    }

    // ---- The controls screen's picture of a pad (controls_screen_360, 2048x1024 DXT1) ----
    inline constexpr uint64_t kPadPictureHash = 0xA09B6F82E4C3FFDEull;
    inline constexpr uint32_t kPadPictureW = 2048, kPadPictureH = 1024;

    // The maker's name and logo go; with a keyboard each line gets its key.
    inline Canvas PadPicture(std::vector<Rgba>& px, int scale, Style style, const Keys& keys)
    {
        const int w = int(kPadPictureW), h = int(kPadPictureH);
        for (int x = 1008; x < 1118; x++)   // the name: the plastic above and below it
            for (int y = 422; y < 450; y++)
            {
                const Rgba &a = px[size_t(421) * w + x], &b = px[size_t(450) * w + x];
                const float t = (y - 421) / 29.0f;
                px[size_t(y) * w + x] = { uint8_t(a.r + (b.r - a.r) * t), uint8_t(a.g + (b.g - a.g) * t), uint8_t(a.b + (b.b - a.b) * t), a.a };
            }
        Canvas c = Enlarge(px, w, h, scale, false);
        // The screen is 16:9, the picture 2:1: this much wider than high in its own pixels.
        const float wide = (2048 / 1920.0f) / (1024 / 1080.0f);
        auto box = [&](float x, float y, float r) {   // on a 1920x1080 screen
            const float cx = x * 2048 / 1920, cy = y * 1024 / 1080, ry = r * 1024 / 1080, rx = ry * wide;
            return Icon{ Sym::A, cx - rx * 1.4f, cy - ry, cx + rx * 1.4f, cy + ry, false, { cx - rx * 1.4f, cy - ry, cx + rx * 1.4f, cy + ry } };
        };
        // Where the logo was: a plain dark button.
        Paint(c, box(995, 583, 51.5f), wide, [&](float x, float y) {
            return Forged(x, y, [](float a, float b) { return std::sqrt(a * a + b * b) - 31.6f; }, 31.6f, Mark{ {}, {}, 0, 0 }, nullptr, 4.5f, true);
        });
        if (style != Style::Keyboard)
            return c;
        static const struct { const char* id; float x, y; } kLines[] = {
            { "LT", 170, 292 },   { "LB", 170, 427 },   { "MOVE", 170, 560 },   { "DPAD_UP", 170, 764 }, { "DPAD_LEFT", 170, 830 }, { "DPAD_DOWN", 170, 897 },
            { "RT", 1805, 292 },  { "RB", 1805, 427 },  { "Y", 1805, 567 },     { "B", 1805, 633 },      { "A", 1805, 767 },        { "X", 1805, 834 },
            { "BACK", 675, 232 }, { "START", 1322, 232 }, { "LOOK", 1400, 930 },
        };
        for (auto& line : kLines)
        {
            Label label;
            if (!keys(line.id, label))
                continue;
            const Mark m = CapWords(label);
            Paint(c, box(line.x, line.y, 29), wide, [&](float x, float y) { return Cap(x, y, label, m, false); });
        }
        return c;
    }

    inline Canvas Redraw(const Sheet& sheet, const std::vector<Rgba>& src, int scale, Style style, const Keys& keys)
    {
        Canvas c = Enlarge(src, int(sheet.w), int(sheet.h), scale, false);
        if (style == Style::Xbox)
            return c;
        for (auto& icon : sheet.icons)
        {
            Draw(c, icon, style, keys, sheet.text);
            if (!icon.pressed && !sheet.text)
                continue;
            for (int y = int(icon.y0 * c.s); y < std::min(c.h, int(icon.y1 * c.s)); y++)
                for (int x = int(icon.x0 * c.s); x < std::min(c.w, int(icon.x1 * c.s)); x++)
                {
                    uint8_t* p = &c.px[(size_t(y) * c.w + x) * 4];
                    if (sheet.text)   // how bright it is, as one channel
                    {
                        const int lit = std::max({ p[0], p[1], p[2] }) * p[3] / 255;
                        const int v = lit;
                        p[0] = p[1] = p[2] = p[3] = uint8_t(v);
                    }
                    else
                        for (int k = 0; k < 3; k++)
                            p[k] = uint8_t(p[k] * 5 / 8);
                }
        }
        return c;
    }
}
