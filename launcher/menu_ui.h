// The launcher's window, in the same style as the F1 menu in the game (xenia_bridge.cpp,
// DrawSettings), after Blades of Time's own menus: the open section's name in
// large gold letters over a fine line, the sections down the left with the game's gold spear
// beside the chosen one, the options in a dark see-through panel, over the project's picture.
// Positions are in units of a 1920 x 1080 page; K() scales them to the window.
//
// Every option is one child control of the class below, so Tab, the arrow keys and
// the mouse work as in any window. A row answers the messages of the control it
// stands for: CB_* (a list), BM_*CHECK (on / off) and TBM_* (a slider).
#pragma once

#include "theme.h"

#include <objidl.h>

#include <map>
#include <memory>
#include <tuple>
#include <windowsx.h>

#ifdef NOMINMAX
namespace Gdiplus
{
    using std::max;
    using std::min;
}
#endif
#include <functional>
#include <gdiplus.h>

namespace blades::ui
{
    enum class Kind { Tab, List, Check, Slider, Button, Foot, Play, Help, Note };

    constexpr wchar_t kClass[] = L"BLADESRow";
    // The colours of the game's menus, as the F1 menu's: dark glass, pale gold and dark red.
    constexpr COLORREF kBlack = RGB(8, 7, 7), kCoal = RGB(20, 17, 17), kSilver = RGB(198, 180, 148), kSilverDim = RGB(120, 98, 68),
                       kBone = RGB(238, 222, 192), kOff = RGB(120, 110, 96), kWhite = RGB(255, 255, 255), kIce = RGB(240, 200, 130),
                       kGold = RGB(200, 156, 92), kTitleGold = RGB(244, 218, 164), kGlow = RGB(74, 22, 14);
    constexpr float kPi = 3.14159265f;

    inline float s_k = 0.5625f;   // pixels per unit of the 1920 x 1080 layout
    inline int K(float v) { return int(std::lround(v * s_k)); }

    inline Gdiplus::Color C(COLORREF c, float a = 1)
    {
        return Gdiplus::Color(BYTE(std::clamp(a, 0.0f, 1.0f) * 255), GetRValue(c), GetGValue(c), GetBValue(c));
    }

    // ---- A picture to draw on (top-down 32-bit DIB with its own DC); positions in pixels ----
    struct Canvas
    {
        int w, h;
        HDC dc;
        HBITMAP bmp;
        HGDIOBJ old;
        uint8_t* bits = nullptr;
        std::unique_ptr<Gdiplus::Graphics> g;
        Canvas(int w_, int h_) : w(std::max(1, w_)), h(std::max(1, h_))
        {
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
            bi.bmiHeader.biWidth = w;
            bi.bmiHeader.biHeight = -h;
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            dc = CreateCompatibleDC(nullptr);
            void* p = nullptr;
            bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &p, nullptr, 0);
            bits = static_cast<uint8_t*>(p);
            old = SelectObject(dc, bmp);
            g = std::make_unique<Gdiplus::Graphics>(dc);
            g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            g->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
        }
        Canvas(const Canvas&) = delete;
        Canvas& operator=(const Canvas&) = delete;
        ~Canvas()
        {
            g.reset();
            SelectObject(dc, old);
            DeleteObject(bmp);
            DeleteDC(dc);
        }
        void Finish()   // before the pixels are read or written directly
        {
            g->Flush(Gdiplus::FlushIntentionSync);
            GdiFlush();
        }
        void Copy(const Canvas& from, int x, int y)
        {
            Finish();
            BitBlt(dc, 0, 0, w, h, from.dc, x, y, SRCCOPY);
            GdiFlush();
        }
        void Blend(int x, int y, COLORREF c, float a)
        {
            if (x < 0 || y < 0 || x >= w || y >= h || a <= 0 || !bits)
                return;
            a = std::min(a, 1.0f);
            uint8_t* p = bits + (size_t(y) * w + x) * 4;
            p[0] = uint8_t(p[0] + (GetBValue(c) - p[0]) * a);
            p[1] = uint8_t(p[1] + (GetGValue(c) - p[1]) * a);
            p[2] = uint8_t(p[2] + (GetRValue(c) - p[2]) * a);
        }
        void Line(float x0, float y0, float x1, float y1, float width, COLORREF c, float a = 1)
        {
            Gdiplus::Pen pen(C(c, a), width);
            g->DrawLine(&pen, x0, y0, x1, y1);
        }
        void Rect(float x, float y, float w_, float h_, COLORREF c, float a = 1)
        {
            Gdiplus::SolidBrush brush(C(c, a));
            g->FillRectangle(&brush, x, y, w_, h_);
        }
        void Shade(float x, float y, float w_, float h_, COLORREF c0, float a0, COLORREF c1, float a1)   // top to bottom
        {
            Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(0, y - 0.5f), Gdiplus::PointF(0, y + h_ + 0.5f), C(c0, a0), C(c1, a1));
            g->FillRectangle(&brush, x, y, w_, h_);
        }
        void Disc(float x, float y, float r, COLORREF c, float a = 1)
        {
            Gdiplus::SolidBrush brush(C(c, a));
            g->FillEllipse(&brush, x - r, y - r, r * 2, r * 2);
        }
        // from, to: in half turns, clockwise from the right.
        void Arc(float x, float y, float r, float width, COLORREF c, float a = 1, float from = 0, float to = 2)
        {
            Gdiplus::Pen pen(C(c, a), width);
            if (to - from >= 2)
                g->DrawEllipse(&pen, x - r, y - r, r * 2, r * 2);
            else
                g->DrawArc(&pen, x - r, y - r, r * 2, r * 2, from * 180, (to - from) * 180);
        }
        // The arrow at either side of a value.
        void Chevron(float x, float y, float s, int dir, COLORREF c, float a = 1)
        {
            Gdiplus::Pen pen(C(c, a), std::max(1.2f, s * 0.2f));
            const Gdiplus::PointF p[3] = { { x - dir * s * 0.35f, y - s * 0.8f }, { x + dir * s * 0.35f, y }, { x - dir * s * 0.35f, y + s * 0.8f } };
            g->DrawLines(&pen, p, 3);
        }
        void Fill(const Gdiplus::PointF* p, int n, COLORREF top, COLORREF bottom, float y0, float y1, float a = 1)
        {
            Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(0, y0 - 0.5f), Gdiplus::PointF(0, y1 + 0.5f), C(top, a), C(bottom, a));
            g->FillPolygon(&brush, p, n);
        }
        void Fill(const Gdiplus::PointF* p, int n, COLORREF c, float a = 1)
        {
            Gdiplus::SolidBrush brush(C(c, a));
            g->FillPolygon(&brush, p, n);
        }
        void Outline(const Gdiplus::PointF* p, int n, COLORREF c, float width, float a = 1)
        {
            Gdiplus::Pen pen(C(c, a), width);
            g->DrawPolygon(&pen, p, n);
        }
        // Left to right.
        void Fade(float x, float y, float w_, float h_, COLORREF c0, float a0, COLORREF c1, float a1)
        {
            Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(x - 0.5f, 0), Gdiplus::PointF(x + w_ + 0.5f, 0), C(c0, a0), C(c1, a1));
            g->FillRectangle(&brush, x, y, w_, h_);
        }
        // Behind the chosen item: a dark red strip that dies away at its left, a gold line above
        // and below it.
        void Lit(float x, float y, float w_, float h_, float a = 1)
        {
            const float in = w_ * 0.45f, t = std::max(1.0f, std::floor(2 * s_k));
            y = std::floor(y), h_ = std::floor(h_);
            auto band = [&](float y0, float tall, COLORREF c, float strong) {
                Fade(x, y0, in, tall, c, 0, c, strong);
                Rect(x + in, y0, w_ - in, tall, c, strong);
            };
            band(y, h_, kGlow, 0.82f * a);
            band(y, t, kGold, 0.95f * a);
            band(y + h_ - t, t, kGold, 0.95f * a);
        }
        // A small gold diamond, at the ends of lines and bars.
        void Knot(float x, float y, float r, COLORREF col = kGold)
        {
            for (int pass = 0; pass < 2; pass++)
            {
                const float s = pass ? r * 0.68f : r;
                const Gdiplus::PointF p[4] = { { x - s, y }, { x, y - s }, { x + s, y }, { x, y + s } };
                Fill(p, 4, pass ? col : kBlack);
            }
        }
        // A curved blade: thick in its middle, a point at each end.
        void Blade(Gdiplus::PointF a, Gdiplus::PointF b, Gdiplus::PointF c, Gdiplus::PointF d, float width, COLORREF dark, COLORREF light, float alpha = 1)
        {
            constexpr int n = 24;
            for (int pass = 0; pass < 2; pass++)
            {
                Gdiplus::PointF p[(n + 1) * 2];
                for (int i = 0; i <= n; i++)
                {
                    const float t = float(i) / n, q = 1 - t;
                    const float px = q * q * q * a.X + 3 * q * q * t * b.X + 3 * q * t * t * c.X + t * t * t * d.X,
                                py = q * q * q * a.Y + 3 * q * q * t * b.Y + 3 * q * t * t * c.Y + t * t * t * d.Y;
                    const float dx = q * q * (b.X - a.X) + 2 * q * t * (c.X - b.X) + t * t * (d.X - c.X),
                                dy = q * q * (b.Y - a.Y) + 2 * q * t * (c.Y - b.Y) + t * t * (d.Y - c.Y);
                    const float len = std::max(0.001f, std::sqrt(dx * dx + dy * dy)),
                                half = width * (pass ? 0.55f : 1.0f) * 0.5f * std::max(0.0f, std::sin(kPi * std::pow(t, 0.7f)));
                    p[i] = Gdiplus::PointF(px - dy / len * half, py + dx / len * half);
                    p[(n + 1) * 2 - 1 - i] = Gdiplus::PointF(px + dy / len * half, py - dx / len * half);
                }
                Gdiplus::SolidBrush brush(C(pass ? light : dark, alpha));
                g->FillPolygon(&brush, p, (n + 1) * 2, Gdiplus::FillModeWinding);
            }
        }
        // The game's gold spear, its point in direction dir: a long point, a short tail and two
        // curved blades round a ring. r: half its height.
        void Spear(float x, float y, float r, float dir)
        {
            auto at = [&](float ax, float ay) { return Gdiplus::PointF(x + dir * ax * r, y + ay * r); };
            const COLORREF dark = RGB(40, 18, 8), mid = RGB(196, 138, 66), light = RGB(250, 220, 150);
            for (int pass = 0; pass < 3; pass++)
            {
                const COLORREF col = pass == 0 ? dark : pass == 1 ? mid : light;
                const float fat = pass == 0 ? 0.34f : pass == 1 ? 0.24f : 0.10f, out = pass == 0 ? 0.12f : pass == 2 ? -0.25f : 0.0f;
                const Gdiplus::PointF point[3] = { at(0.1f, -fat), at(4.6f + out * 2, 0), at(0.1f, fat) }, tail[3] = { at(-0.1f, -fat), at(-2.0f - out, 0), at(-0.1f, fat) };
                Fill(point, 3, col);
                Fill(tail, 3, col);
            }
            for (float up : { -1.0f, 1.0f })
                Blade(at(-1.05f, up * 0.55f), at(-0.65f, up * 1.05f), at(0.45f, up * 1.35f), at(0.95f, up * 0.42f), r * 0.42f, dark, mid);
            Disc(x, y, r * 0.52f, dark);
            Arc(x, y, r * 0.44f, std::max(1.0f, r * 0.16f), light);
            Disc(x, y, r * 0.16f, mid);
        }
        // The head of the page: darker glass, a fine gold line under it. Returns where the middle
        // of a title goes.
        float Band(float h_)
        {
            const float W = float(w), u = std::max(1.0f, std::floor(2 * s_k));
            Shade(0, 0, W, h_, kBlack, 0.80f, kBlack, 0.55f);
            Rect(0, std::floor(h_) - u, W, u, kGold, 0.60f);
            return h_ * 0.5f;
        }
        // Either side of a title: the spear, pointing away from it.
        void TitlePlate(float x, float y, float halfW, float half)
        {
            for (float side : { -1.0f, 1.0f })
                Spear(x + side * halfW, y, half * 0.62f, side);
        }
        // A button: dark red in a gold edge, brighter when chosen.
        void Plate(float x, float y, float w_, float h_, bool hot, bool enabled = true)
        {
            const float a = enabled ? 1.0f : 0.45f;
            hot = hot && enabled;
            const COLORREF edge = hot ? RGB(112, 34, 20) : RGB(34, 14, 11), core = hot ? RGB(158, 58, 32) : RGB(62, 24, 17);
            Shade(x, y, w_, h_ / 2, edge, a, core, a);
            Shade(x, y + h_ / 2, w_, h_ / 2, core, a, edge, a);
            Gdiplus::Pen pen(C(hot ? kTitleGold : kGold, a), std::max(1.0f, 1.6f * s_k));
            g->DrawRectangle(&pen, x, y, w_, h_);
        }
        // Dark glass in a fine gold line, a diamond at each corner (or, for a bar, at each end).
        void Frame(float x, float y, float w_, float h_, float dark, bool bar = false)
        {
            const float u = std::max(1.0f, std::floor(2 * s_k)), r = 9 * s_k;
            Shade(x, y, w_, h_ / 2, kBlack, dark, RGB(18, 14, 14), dark);
            Shade(x, y + h_ / 2, w_, h_ / 2, RGB(18, 14, 14), dark, kBlack, dark);
            Gdiplus::Pen outer(C(RGB(0, 0, 0), 0.8f), u * 3), inner(C(kGold, 0.60f), u);
            g->DrawRectangle(&outer, x, y, w_, h_);
            g->DrawRectangle(&inner, x, y, w_, h_);
            for (int i = 0; i < (bar ? 2 : 4); i++)
                Knot(i & 1 ? x + w_ : x, bar ? y + h_ / 2 : i & 2 ? y + h_ : y, r);
        }
    };

    // ---- Lettering: wide serif letters, as the game's menus have (a Bookman; Georgia is the
    // nearest every Windows has, and as its figures hang below the line, those are Palatino's) ----
    inline Gdiplus::Font& Font(float px, bool figures)
    {
        static std::map<std::pair<int, bool>, std::unique_ptr<Gdiplus::Font>> cache;
        auto& f = cache[{ int(px * 4), figures }];
        for (const wchar_t* name : { L"Bookman Old Style", figures ? L"Palatino Linotype" : L"Georgia", L"Segoe UI", L"Arial" })
            if (!f)
            {
                Gdiplus::FontFamily family(name);
                if (family.IsAvailable())
                    f = std::make_unique<Gdiplus::Font>(&family, px, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
            }
        if (!f)
            f = std::make_unique<Gdiplus::Font>(Gdiplus::FontFamily::GenericSansSerif(), px, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        return *f;
    }
    // The text in runs of figures and of anything else.
    inline std::vector<std::pair<std::wstring, bool>> Runs(const std::wstring& text)
    {
        std::vector<std::pair<std::wstring, bool>> runs;
        for (wchar_t ch : text)
        {
            const bool figure = ch >= L'0' && ch <= L'9';
            if (runs.empty() || runs.back().second != figure)
                runs.push_back({ L"", figure });
            runs.back().first += ch;
        }
        return runs;
    }
    inline Gdiplus::StringFormat& Format()
    {
        static std::unique_ptr<Gdiplus::StringFormat> f;
        if (!f)
        {
            f.reset(Gdiplus::StringFormat::GenericTypographic()->Clone());
            f->SetFormatFlags(f->GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
        }
        return *f;
    }
    struct Style { float size; };   // units
    inline float Width(const std::wstring& text, const Style& s)
    {
        static Canvas c(1, 1);
        float w = 0;
        for (auto& [run, figures] : Runs(text))
        {
            Gdiplus::RectF box;
            c.g->MeasureString(run.c_str(), INT(run.size()), &Font(s.size * s_k, figures), Gdiplus::PointF(0, 0), &Format(), &box);
            w += box.Width;
        }
        return w;
    }
    // y is the middle of the capitals; smaller if it is wider than `room` (0: no limit). Returns the width.
    inline float Text(Canvas& c, Style s, float x, float y, float room, const Gdiplus::Brush& brush, const std::wstring& text, UINT align = TA_LEFT)
    {
        float w = Width(text, s);
        while (room > 0 && w > room && s.size > 15)
            s.size -= 1, w = Width(text, s);
        x = align == TA_CENTER ? x - w / 2 : align == TA_RIGHT ? x - w : x;
        const float px = s.size * s_k, foot = std::round(y + px * 0.32f);   // on a whole pixel: crisp feet
        for (auto& [run, figures] : Runs(text))
        {
            Gdiplus::Font& font = Font(px, figures);
            Gdiplus::FontFamily family;
            font.GetFamily(&family);
            const float ascent = px * family.GetCellAscent(0) / std::max<float>(1, family.GetEmHeight(0));
            Gdiplus::RectF box;
            c.g->DrawString(run.c_str(), INT(run.size()), &font, Gdiplus::PointF(x, foot - ascent), &Format(), &brush);
            c.g->MeasureString(run.c_str(), INT(run.size()), &font, Gdiplus::PointF(0, 0), &Format(), &box);
            x += box.Width;
        }
        return w;
    }
    inline float Text(Canvas& c, Style s, float x, float y, float room, COLORREF col, const std::wstring& text, UINT align = TA_LEFT, float a = 1)
    {
        Gdiplus::SolidBrush brush(C(col, a));
        return Text(c, s, x, y, room, brush, text, align);
    }
    inline std::wstring Upper(std::wstring s)
    {
        for (auto& c : s)
            c = wchar_t(towupper(c));
        return s;
    }

    // Titles, in capitals over a dark edge.
    inline float Carved(Canvas& c, float size, float x, float y, COLORREF fill, const std::wstring& text, UINT align = TA_LEFT, float room = 0)
    {
        const std::wstring caps = Upper(text);
        const float drop = std::max(1.0f, size * s_k * 0.045f);
        for (int i = 0; i < 4; i++)
                Text(c, { size }, x + (i & 1 ? drop : -drop * 0.5f), y + (i & 2 ? drop : -drop * 0.5f), room, kBlack, caps, align, 0.5f);
        return Text(c, { size }, x, y, room, fill, caps, align);
    }

    // ---- The page behind it all ----
    constexpr float kBandH = 178, kArtW = 1920, kArtH = 1080 - kBandH;   // the picture fills the page under the band
    constexpr float kPanelX = 738, kPanelY = 404, kRowW = 1110, kRowH = 53;
    // Where a row's value starts and how wide it is; how long a slider is.
    constexpr float kValueX = 480, kValueW = 622, kSliderX = kValueX + 40, kSliderW = 440;

    inline std::unique_ptr<Canvas> s_page, s_wall;   // without / with the open section
    // The sections: a list down the left, the chosen one lit.
    constexpr float kListW = 640, kListY = 392, kListPitch = 70;
    // The help line: over the top of the panel (as the F1 menu).
    constexpr float kHelpX = 708, kHelpY = 326, kHelpW = 1182, kHelpH = 52;
    
    inline float ItemY(int i, int count) { (void)count; return kListY + (float(i) + 0.5f) * kListPitch; }

    // art: the project's picture (kArtW x kArtH units), or null.
    inline void PaintPage(HBITMAP art, const std::wstring& version)
    {
        s_page = std::make_unique<Canvas>(K(1920), K(1080));
        s_wall = std::make_unique<Canvas>(K(1920), K(1080));
        Canvas& c = *s_page;
        const float k = s_k, W = float(c.w), H = float(c.h);
        c.Shade(0, 0, W, H, RGB(34, 36, 42), 1, kBlack, 1);
        DIBSECTION d{};
        if (art && c.bits && GetObjectW(art, sizeof(d), &d) && d.dsBm.bmBits && d.dsBm.bmBitsPixel == 32)
        {
            c.Finish();
            const uint8_t* from = static_cast<const uint8_t*>(d.dsBm.bmBits);
            const int top = K(kBandH);
            for (int y = 0; y < std::min<int>(d.dsBm.bmHeight, c.h - top); y++)
                for (int x = 0; x < std::min<int>(d.dsBm.bmWidth, c.w); x++)
                {
                    const uint8_t* p = from + size_t(y) * d.dsBm.bmWidthBytes + size_t(x) * 4;
                    c.Blend(x, y + top, RGB(p[2], p[1], p[0]), 1);
                }
        }
        // Dark behind the menu: the picture's own lettering would run through the options.
        c.Shade(0, 330 * k, W, 230 * k, kBlack, 0, kBlack, 1);
        c.Rect(0, 560 * k, W, H - 560 * k, kBlack, 1);
        c.Fade(0, 0, 900 * k, H, kBlack, 0.62f, kBlack, 0);
        c.Frame((kPanelX - 30) * k, (kPanelY - 14) * k, (1890 - kPanelX + 30) * k, (948 - kPanelY + 14) * k, 0.60f);
        c.Frame(30 * k, 962 * k, 1860 * k, 104 * k, 0.66f, true);
        const float y = c.Band(kBandH * k);
        Carved(c, 30, 34 * k, y - 19 * k, kTitleGold, L"Blades of Time");
        Text(c, { 25 }, 34 * k, y + 21 * k, 0, kSilver, L"Recompiled for PC");
        Text(c, { 24 }, 1886 * k, y, 0, kSilver, version, TA_RIGHT);
        c.Finish();
    }

    // The page with its section open: the section's name between two spears.
    inline void PaintSection(const std::wstring& name, int index, int count)
    {
        (void)index;
        (void)count;
        if (!s_page || !s_wall)
            return;
        Canvas& c = *s_wall;
        c.Copy(*s_page, 0, 0);
        const float k = s_k, y = kBandH * 0.5f * k, half = Width(name, { 74 }) / 2;
        c.TitlePlate(960 * k, y, half + 62 * k, 38 * k);
        const float drop = std::max(1.0f, 3 * k);
        Text(c, { 74 }, 960 * k + drop, y + drop, 0, kBlack, name, TA_CENTER, 0.8f);
        Text(c, { 74 }, 960 * k, y, 0, kTitleGold, name, TA_CENTER);
        c.Finish();
    }

    // ---- Rows ----
    struct RowData
    {
        Kind kind = Kind::Button;
        std::wstring button, help, suffix;
        std::vector<std::wstring> items;
        int value = 0, lo = 0, hi = 100;
        bool on = false;   // a tab: its section is the open one
        long swatch = -1;  // a button for a colour: the colour
        std::function<void()> changed;   // the value was changed here
        bool dragging = false;
    };
    inline RowData* Data(HWND h) { return reinterpret_cast<RowData*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

    inline HWND s_lit = nullptr, s_help = nullptr;   // the chosen row; where its help goes
    inline std::wstring s_sectionHelp;

    inline void Light(HWND row)
    {
        if (row == s_lit)
            return;
        HWND before = s_lit;
        s_lit = row;
        for (HWND h : { before, row })
            if (h && IsWindow(h))
                InvalidateRect(h, nullptr, FALSE);
        RowData* d = row ? Data(row) : nullptr;
        if (s_help)
            SetWindowTextW(s_help, d && !d->help.empty() ? d->help.c_str() : s_sectionHelp.c_str());
    }

    inline std::wstring TextOf(HWND h)
    {
        std::wstring s(size_t(GetWindowTextLengthW(h)) + 1, L'\0');
        s.resize(size_t(GetWindowTextW(h, s.data(), int(s.size()))));
        return s;
    }

    inline void PaintRow(HWND hwnd, Canvas& c)
    {
        RowData& d = *Data(hwnd);
        RECT r;
        GetWindowRect(hwnd, &r);
        MapWindowPoints(nullptr, GetParent(hwnd), reinterpret_cast<POINT*>(&r), 2);
        if (s_wall)
            c.Copy(*s_wall, r.left, r.top);
        const bool enabled = IsWindowEnabled(hwnd), lit = hwnd == s_lit && enabled;
        const float k = s_k, u = std::max(1.0f, 2 * k), w = float(c.w), h = float(c.h), mid = h / 2;
        const std::wstring text = TextOf(hwnd);

        if (d.kind == Kind::Help)
        {
            // Centred over the panel; one line, or two smaller ones.
            c.Fade(0, 0, w / 2, h, kBlack, 0, kBlack, 0.62f);
            c.Fade(w / 2, 0, w / 2, h, kBlack, 0.62f, kBlack, 0);
            const float room = w - 60 * k;
            if (Style s{ 26 }; Width(text, s) <= room)
                Text(c, s, w / 2, mid, 0, kWhite, text, TA_CENTER);
            else
            {
                s.size = 22;
                size_t cut = text.rfind(L' ', text.size() / 2 + 8);
                cut = cut == std::wstring::npos ? text.size() : cut;
                Text(c, s, w / 2, mid - 12 * k, room, kWhite, text.substr(0, cut), TA_CENTER);
                Text(c, s, w / 2, mid + 12 * k, room, kWhite, text.substr(std::min(cut + 1, text.size())), TA_CENTER);
            }
            return;
        }
        if (d.kind == Kind::Note)
        {
            Text(c, { 25 }, 0, mid, w, kBone, text);
            return;
        }
        if (d.kind == Kind::Tab)
        {
            if (d.on || lit)
                c.Lit(30 * k, h * 0.12f, w - 30 * k, h * 0.76f, d.on ? 1 : 0.45f);
            // Right-aligned beside the spear, as the main menu's.
            if (d.on)
                c.Spear(w - 108 * k, mid, 21 * k, 1);
            Carved(c, 38, w - 170 * k, mid, d.on || lit ? kWhite : kBone, text, TA_RIGHT, w - 200 * k);
            return;
        }
        if (d.kind == Kind::Foot || d.kind == Kind::Play)
        {
            const bool play = d.kind == Kind::Play;
            c.Plate(u, u, w - 2 * u, h - 2 * u, lit, enabled);
            if (play)
                Carved(c, 50, w / 2, mid, enabled ? kWhite : kOff, text, TA_CENTER);
            else
                Text(c, { 28 }, w / 2, mid, w - 30 * k, !enabled ? kOff : lit ? kWhite : kBone, text, TA_CENTER);
            return;
        }

        // An option: its name up to the middle, the value after it; the chosen one is lit.
        const float vx = kValueX * k, vw = kValueW * k;
        if (lit)
            c.Lit(4 * k, h * 0.07f, w - 8 * k, h * 0.86f);
        const float y = mid - k;
        const Style name{ 29 }, plain{ 28 };
        Text(c, name, vx - 26 * k, y, (kValueX - 60) * k, !enabled ? kOff : lit ? kWhite : kBone, text, TA_RIGHT);
        const COLORREF ink = lit ? kWhite : kBone;
        if (d.kind == Kind::Slider)
        {
            // A bar: gold in a thin gold case, a diamond at either end.
            const float sx = kSliderX * k, full = kSliderW * k, x = sx + full * float(d.value - d.lo) / float(std::max(1, d.hi - d.lo)), t = std::round(8 * k), n = std::max(1.0f, 1.6f * k);
            c.Rect(sx - n * 3, y - t - n * 3, full + n * 6, t * 2 + n * 6, RGB(8, 6, 6));
            {
                Gdiplus::Pen pen(C(lit ? kIce : RGB(140, 110, 70)), n);
                c.g->DrawRectangle(&pen, sx - n * 1.5f, y - t - n * 1.5f, full + n * 3, t * 2 + n * 3);
            }
            c.Shade(sx, y - t, full, t * 2, RGB(22, 16, 14), 1, RGB(44, 34, 28), 1);
            if (x > sx + 1)
                c.Shade(sx, y - t, x - sx, t * 2, RGB(246, 216, 152), 1, RGB(176, 122, 58), 1);
            for (int side : { -1, 1 })
                c.Knot((side < 0 ? sx : sx + full) + side * 12 * k, y, 11 * k, lit ? kWhite : kGold);
            Text(c, plain, vx + vw - 14 * k, y, 0, ink, std::to_wstring(d.value) + d.suffix, TA_RIGHT);
            return;
        }
        if (d.kind == Kind::Button)
        {
            const float bw = std::max(150.0f * k, Width(d.button, plain) + 60 * k), bh = 42 * k;
            c.Plate(vx + 40 * k, y - bh / 2, bw, bh, lit, enabled);
            if (d.swatch >= 0)
            {
                c.Rect(vx + 46 * k, y - bh / 2 + 6 * k, bw - 12 * k, bh - 12 * k, COLORREF(d.swatch));
                Gdiplus::Pen pen(C(kBlack, 0.8f), std::max(1.0f, k));
                c.g->DrawRectangle(&pen, vx + 46 * k, y - bh / 2 + 6 * k, bw - 12 * k, bh - 12 * k);
            }
            else
                Text(c, { 28 }, vx + 40 * k + bw / 2, y, 0, !enabled ? kOff : lit ? kWhite : kBone, d.button, TA_CENTER);
            return;
        }
        const bool check = d.kind == Kind::Check;
        const std::wstring value = check ? (d.value ? L"On" : L"Off") : d.value >= 0 && size_t(d.value) < d.items.size() ? d.items[size_t(d.value)] : L"";
        const float vt = vx + 40 * k, wide = Text(c, plain, vt, y, vw - 100 * k, ink, value);
        if (lit)   // the arrows; On and Off have one, on the side the value can move to
        {
            if (!check || d.value)
                c.Chevron(vx + 16 * k, y, 12 * k, -1, kIce);
            if (!check || !d.value)
                c.Chevron(check ? vt + wide + 24 * k : vx + vw - 34 * k, y, 12 * k, 1, kIce);
        }
    }

    // ---- The list that opens from a row (an owner-drawn menu) ----
    struct MenuItem { int id; std::wstring text; bool current; };   // id 0: a line
    inline std::vector<MenuItem> s_menuItems;
    inline int PickFrom(HWND owner, const std::vector<MenuItem>& items, POINT at, UINT align)
    {
        s_menuItems = items;
        HMENU menu = CreatePopupMenu();
        MENUINFO mi{ sizeof(mi) };
        mi.fMask = MIM_BACKGROUND;
        mi.hbrBack = theme::Brush(kCoal);
        SetMenuInfo(menu, &mi);
        for (size_t i = 0; i < s_menuItems.size(); i++)
            AppendMenuW(menu, MF_OWNERDRAW | (s_menuItems[i].id ? 0 : MF_DISABLED), UINT_PTR(s_menuItems[i].id), LPCWSTR(i));
        const int pick = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_TOPALIGN | align, at.x, at.y, 0, owner, nullptr);
        DestroyMenu(menu);
        return pick;
    }
    inline POINT BelowValue(HWND row)
    {
        RECT r;
        GetWindowRect(row, &r);
        return { r.left + K(kValueX + 40), r.bottom - K(4) };
    }
    // For the window's WM_MEASUREITEM / WM_DRAWITEM.
    inline bool MenuMessage(UINT msg, LPARAM lp)
    {
        if (msg == WM_MEASUREITEM)
        {
            auto& m = *reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            if (m.CtlType != ODT_MENU || m.itemData >= s_menuItems.size())
                return false;
            m.itemWidth = UINT(std::max(int(Width(s_menuItems[m.itemData].text, { 29 })) + K(30), K(300)));
            m.itemHeight = UINT(s_menuItems[m.itemData].id ? K(48) : K(14));
            return true;
        }
        if (msg == WM_DRAWITEM)
        {
            auto& d = *reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if (d.CtlType != ODT_MENU || d.itemData >= s_menuItems.size())
                return false;
            const MenuItem& item = s_menuItems[d.itemData];
            const int w = d.rcItem.right - d.rcItem.left, h = d.rcItem.bottom - d.rcItem.top;
            Canvas c(w, h);
            RECT all{ 0, 0, w, h };
            FillRect(c.dc, &all, theme::Brush(kCoal));
            const bool hot = item.id && (d.itemState & ODS_SELECTED);
            if (!item.id)
                c.Line(float(K(16)), h * 0.5f, float(w - K(16)), h * 0.5f, 1, kSilverDim, 0.5f);
            else
            {
                if (hot)
                {
                    c.Lit(0, 0, float(w), float(h));
                }
                Text(c, { 29 }, float(K(22)), h * 0.5f, float(w - K(30)), hot ? kWhite : item.current ? kIce : kBone, item.text);
            }
            c.Finish();
            BitBlt(d.hDC, d.rcItem.left, d.rcItem.top, w, h, c.dc, 0, 0, SRCCOPY);
            return true;
        }
        return false;
    }

    inline void Clicked(HWND h) { SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), BN_CLICKED), LPARAM(h)); }

    // A list's choice changed (as a combo box tells its window).
    inline void Chosen(HWND h) { SendMessageW(GetParent(h), WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(h), CBN_SELCHANGE), LPARAM(h)); }

    inline void Change(HWND h, int by)
    {
        RowData& d = *Data(h);
        if (d.kind == Kind::Check)
            d.value = !d.value;
        else if (d.kind == Kind::List && !d.items.empty())
            d.value = (d.value + by + int(d.items.size())) % int(d.items.size());
        else if (d.kind == Kind::Slider)
            d.value = std::clamp(d.value + by * std::max(1, (d.hi - d.lo) / 100), d.lo, d.hi);
        InvalidateRect(h, nullptr, FALSE);
        if (d.kind == Kind::List)
            Chosen(h);
        if (d.changed)
            d.changed();
    }
    inline void Press(HWND h)
    {
        RowData& d = *Data(h);
        if (d.kind == Kind::Check)
            Change(h, 1);
        else if (d.kind == Kind::List)
        {
            std::vector<MenuItem> items;
            for (size_t i = 0; i < d.items.size(); i++)
                items.push_back({ int(i) + 1, d.items[i], int(i) == d.value });
            if (int pick = PickFrom(GetParent(h), items, BelowValue(h), TPM_LEFTALIGN))
            {
                d.value = pick - 1;
                Chosen(h);
                if (d.changed)
                    d.changed();
            }
            InvalidateRect(h, nullptr, FALSE);
        }
        else if (d.kind != Kind::Slider)
            Clicked(h);
    }

    // Between the ring and the options.
    inline void FocusRing(HWND from)
    {
        for (HWND h = GetWindow(GetParent(from), GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
            if (RowData* d = Data(h); d && d->kind == Kind::Tab && d->on)
                SetFocus(h);
    }
    inline void FocusOptions(HWND from)
    {
        for (HWND h = GetWindow(GetParent(from), GW_CHILD); h; h = GetWindow(h, GW_HWNDNEXT))
            if (RowData* d = Data(h); d && d->kind != Kind::Tab && IsWindowVisible(h))
            {
                SetFocus(h);
                return;
            }
    }

    inline LRESULT CALLBACK RowProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
    {
        RowData* d = Data(h);
        if (!d)
            return DefWindowProcW(h, msg, wp, lp);
        const bool still = d->kind == Kind::Help || d->kind == Kind::Note;
        auto drag = [&](int x) {
            const float w = float(K(kSliderW)), t = std::clamp((x - K(kSliderX)) / w, 0.0f, 1.0f);
            d->value = d->lo + int(std::lround(t * float(d->hi - d->lo)));
            InvalidateRect(h, nullptr, FALSE);
            if (d->changed)
                d->changed();
        };
        switch (msg)
        {
        case WM_NCDESTROY:
            if (s_lit == h) s_lit = nullptr;
            if (s_help == h) s_help = nullptr;
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            delete d;
            break;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            RECT r;
            GetClientRect(h, &r);
            Canvas c(r.right, r.bottom);
            PaintRow(h, c);
            c.Finish();
            BitBlt(dc, 0, 0, r.right, r.bottom, c.dc, 0, 0, SRCCOPY);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_SETTEXT:
        case WM_ENABLE:
            InvalidateRect(h, nullptr, FALSE);
            break;
        case WM_NCHITTEST: return still ? HTTRANSPARENT : HTCLIENT;
        case WM_GETDLGCODE:
        {
            LRESULT code = DLGC_WANTARROWS;
            if (lp && reinterpret_cast<MSG*>(lp)->message == WM_KEYDOWN && wp == VK_RETURN)
                code |= DLGC_WANTMESSAGE;
            return code;
        }
        case WM_SETFOCUS:
            Light(h);
            return 0;
        case WM_MOUSEMOVE:
        {
            // Only when the mouse really moved: a list closing over a row must not choose it.
            static POINT last{ -1, -1 };
            POINT now;
            GetCursorPos(&now);
            if (now.x != last.x || now.y != last.y)
                Light(h);
            last = now;
            if (d->dragging)
                drag(GET_X_LPARAM(lp));
            return 0;
        }
        case WM_LBUTTONDBLCLK:
        case WM_LBUTTONDOWN:
        {
            SetFocus(h);
            const int x = GET_X_LPARAM(lp), left = K(kValueX), w = K(kValueW);
            if (d->kind == Kind::Slider)
            {
                if (x >= K(kSliderX - 16) && x <= K(kSliderX + kSliderW + 16))
                {
                    d->dragging = true;
                    SetCapture(h);
                    drag(x);
                }
            }
            else if (d->kind == Kind::List && x < left + K(45) && x > left - K(20))
                Change(h, -1);
            else if (d->kind == Kind::List && x > left + w - K(45))
                Change(h, 1);
            else
                Press(h);
            return 0;
        }
        case WM_LBUTTONUP:
            if (d->dragging)
                ReleaseCapture();
            return 0;
        case WM_CAPTURECHANGED:
            d->dragging = false;
            return 0;
        case WM_KEYDOWN:
            switch (wp)
            {
            case VK_LEFT:
            case VK_RIGHT:
                if (d->kind == Kind::Tab)
                {
                    if (wp == VK_RIGHT)
                        FocusOptions(h);
                }
                else if (d->kind == Kind::Foot || d->kind == Kind::Play)
                    SetFocus(GetNextDlgTabItem(GetParent(h), h, wp == VK_LEFT));
                else if (d->kind != Kind::Button)
                    Change(h, wp == VK_LEFT ? -1 : 1);
                else if (wp == VK_LEFT)
                    FocusRing(h);
                return 0;
            case VK_UP:
            case VK_DOWN:
            {
                HWND next = GetNextDlgTabItem(GetParent(h), h, wp == VK_UP);
                RowData* n = next ? Data(next) : nullptr;
                if (d->kind == Kind::Tab)   // along the ring, showing each section
                {
                    if (n && n->kind == Kind::Tab)
                    {
                        SetFocus(next);
                        Clicked(next);
                    }
                }
                else if (n && n->kind == Kind::Tab)   // up from the first option
                    FocusRing(h);
                else if (n)
                    SetFocus(next);
                return 0;
            }
            case VK_RETURN:
            case VK_SPACE:
                if (d->kind == Kind::Tab)
                    FocusOptions(h);
                else
                    Press(h);
                return 0;
            }
            break;
        // What the rows stand for.
        case CB_ADDSTRING:
            d->items.push_back(reinterpret_cast<const wchar_t*>(lp));
            return LRESULT(d->items.size()) - 1;
        case CB_GETCURSEL:
        case BM_GETCHECK:
        case TBM_GETPOS: return d->value;
        case CB_SETCURSEL:
        case BM_SETCHECK:
            d->value = int(wp);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        case TBM_SETRANGE:
            d->lo = short(LOWORD(lp)), d->hi = short(HIWORD(lp));
            return 0;
        case TBM_SETPOS:
            d->value = std::clamp(int(lp), d->lo, d->hi);
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

    inline void Register(HINSTANCE instance)
    {
        static ULONG_PTR token;
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&token, &input, nullptr);
        WNDCLASSEXW wc{ sizeof(wc) };
        wc.style = CS_DBLCLKS;
        wc.lpfnWndProc = RowProc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClass;
        RegisterClassExW(&wc);
    }

    // x, y, w, h: units of the 1920 x 1080 layout.
    inline HWND Make(HWND parent, Kind kind, int id, const wchar_t* text, float x, float y, float w, float h, const wchar_t* help = L"")
    {
        const bool still = kind == Kind::Help || kind == Kind::Note;
        HWND c = CreateWindowExW(0, kClass, text, WS_CHILD | WS_VISIBLE | (still ? 0 : WS_TABSTOP), K(x), K(y), K(x + w) - K(x), K(y + h) - K(y), parent,
                                 reinterpret_cast<HMENU>(intptr_t(id)), GetModuleHandleW(nullptr), nullptr);
        auto* d = new RowData;
        d->kind = kind;
        d->help = help;
        SetWindowLongPtrW(c, GWLP_USERDATA, LONG_PTR(d));
        if (kind == Kind::Help)
            s_help = c;
        return c;
    }
}
