// Blades of Time: any frame rate, at the right game speed.
//
// The engine (Dagor) runs a level in its variable mode: each frame it measures the real time
// since the last one (82A0B54C, seconds) and moves the world by that. The game then holds its
// world back to 30 a second itself: sub_821C8AC8(limiter) adds the time up (+4) and skips the
// update and the picture until 1/30 s (+8) has gone by. +8 comes from "vsync30fps" in the
// game's settings, and is 0 with that off, which lets every frame through: that is what is
// used here, so the frame rate follows our own pacing (one picture for each guest vblank).
#include "game.h"

#if GAME_BLADES
#include "log.h"
#include "options.h"
#include "os.h"

#include "ppc_context.h"

#include <atomic>
#include <cstdlib>
#include <cstring>

extern "C" void __imp__sub_821C8AC8(PPCContext& ctx, uint8_t* base);

namespace
{
    constexpr uint32_t kStep = 0x82A0B54C;
    std::atomic<double> s_gameSeconds{ 0 }, s_realSeconds{ 0 };

    float LoadFloat(uint8_t* base, uint32_t address)
    {
        uint32_t bits = PPC_LOAD_U32(address);
        float v;
        std::memcpy(&v, &bits, sizeof(v));
        return v;
    }
}

namespace blades::options
{
    double GameSpeed()
    {
        double game = s_gameSeconds.exchange(0), real = s_realSeconds.exchange(0);
        return real > 0 ? game / real : 0;
    }
}

// Showing the picture. It first sleeps until 14 ms after the last one (82AC61B8, in time base
// units of 1/16; 800 a microsecond), which held 120 FPS at 68: that time is moved back, so there
// is nothing left to sleep. The guest's vblank still paces every frame.
extern "C" void __imp__sub_823F5EB0(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_823F5EB0)
{
    static const bool original = std::getenv("BLADES_NO_FPS_UNLOCK") != nullptr;
    constexpr uint32_t kLastShown = 0x82AC61B8;
    static bool logged = false;
    if (!original)
    {
        PPC_STORE_U64(kLastShown, PPC_LOAD_U64(kLastShown) - 800ull * 14000);
        if (!logged)
        {
            logged = true;
            blades::Log("Frame rate: no 14 ms sleep before a picture");
        }
    }
    __imp__sub_823F5EB0(ctx, base);
}

PPC_FUNC(sub_821C8AC8)
{
    static const bool original = std::getenv("BLADES_NO_FPS_UNLOCK") != nullptr;
    static bool logged = false;
    uint32_t limiter = ctx.r3.u32;
    if (!logged)
    {
        logged = true;
        blades::Log("Frame rate: the game's own limit is %.4f s a frame%s", LoadFloat(base, limiter + 8),
                    original ? " (kept, BLADES_NO_FPS_UNLOCK)" : ", lifted; the world moves by real time");
    }
    if (!original)
        PPC_STORE_U32(limiter + 8, 0);
    __imp__sub_821C8AC8(ctx, base);

    // How much time the world moved, against the clock (the Performance lines).
    static uint64_t last = 0;   // game thread only
    uint64_t now = blades::os::MonotonicNs();
    float left = LoadFloat(base, limiter + 4), step = LoadFloat(base, kStep);
    if (original && left > 0 && left < 1.0f / 30)
        return;   // held back: counted with the frame that goes through
    double real = last ? double(now - last) / 1e9 : 0;
    if (real > 0 && real < 0.09)   // not a loading pause: the engine moves at most 0.1 s
    {
        s_gameSeconds = s_gameSeconds + step;
        s_realSeconds = s_realSeconds + real;
    }
    last = now;
}
#endif
