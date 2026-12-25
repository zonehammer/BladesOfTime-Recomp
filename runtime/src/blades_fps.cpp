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
#include "input.h"
#include "log.h"
#include "options.h"
#include "os.h"

#include "ppc_context.h"

#include <algorithm>
#include <atomic>
#include <cmath>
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

// ---- the play camera (TpsCamera) -------------------------------------------------------
// +100 = its turn, +104 = its tilt (radians), +56 = its zoom: 1 / tan(half the picture's
// width), 1.0 in play. Cutscenes have a camera of their own and keep their framing.
namespace
{
    std::atomic<float> s_cameraZoom{ 1.0f };   // the game's own, before the slider
}

// getFov(out*): the scene takes the zoom from here every frame.
extern "C" void __imp__sub_82145FD8(PPCContext& ctx, uint8_t* base);
PPC_FUNC(sub_82145FD8)
{
    const uint32_t out = ctx.r4.u32, caller = uint32_t(ctx.lr);
    __imp__sub_82145FD8(ctx, base);
    const float zoom = LoadFloat(base, out);
    if (!(zoom > 0.01f) || !std::isfinite(zoom))
        return;
    s_cameraZoom.store(zoom, std::memory_order_relaxed);
    const int fov = blades::options::CameraFov();
    static int s_said = -1;
    if (s_said != fov)
    {
        s_said = fov;
        blades::Log("Camera: field of view %d degrees (the game's zoom %.3f, from %08X)", fov, zoom, caller);
    }
    if (fov == blades::options::kGameCameraFov)
        return;
    constexpr double kHalf = 3.14159265358979 / 360.0;
    const float changed = float(zoom * std::tan(blades::options::kGameCameraFov * kHalf) / std::tan(fov * kHalf));
    uint32_t bits;
    std::memcpy(&bits, &changed, 4);
    PPC_STORE_U32(out, bits);
}

// The camera's update(seconds). The mouse's angle goes straight into its turn and tilt first,
// through the game's own setAngles (sub_82142B90), which keeps its limits: one mouse count is
// always the same angle. BLADES_MOUSE_TRACE=1 logs the camera while the mouse moves.
extern "C" void __imp__sub_82143350(PPCContext& ctx, uint8_t* base);
PPC_EXTERN_FUNC(sub_82142B90);
PPC_FUNC(sub_82143350)
{
    static const bool off = std::getenv("BLADES_NO_NATIVE_LOOK") != nullptr;
    static const bool trace = std::getenv("BLADES_MOUSE_TRACE") != nullptr;
    static int s_traceLeft = 0;
    const uint32_t camera = ctx.r3.u32;
    double dx = 0, dy = 0;
    if (!off && ctx.f1.f64 > 0 && !PPC_LOAD_U8(camera + 188) && blades::options::MouseAim() &&
        blades::options::MouseNative() && blades::TakeLookDelta(dx, dy) && (dx != 0 || dy != 0))
    {
        // Sensitivity 50 (the default) = 0.066 degrees a count, as in our other games; less
        // while the game is zoomed in.
        const double zoom = std::clamp(double(s_cameraZoom.load(std::memory_order_relaxed)), 1.0, 10.0);
        const double perCount = 0.066 * blades::options::MouseSensitivity() / 50.0 * 3.14159265358979 / 180.0 / zoom;
        constexpr double kMax = 1.2;
        const double turn = std::clamp(dx * perCount, -kMax, kMax);
        double tilt = std::clamp(dy * perCount, -kMax, kMax);
        if (blades::options::MouseInvertY())
            tilt = -tilt;
        PPCContext call = ctx;
        call.f1.f64 = double(float(LoadFloat(base, camera + 100) - turn));
        call.f2.f64 = double(float(LoadFloat(base, camera + 104) - tilt));
        sub_82142B90(call, base);
        static bool logged = false;
        if (!logged)
        {
            logged = true;
            blades::Log("Mouse: turns the camera itself (camera %08X, sensitivity %d)", camera, blades::options::MouseSensitivity());
        }
        s_traceLeft = 20;
    }
    __imp__sub_82143350(ctx, base);
    if (trace && s_traceLeft > 0)
    {
        s_traceLeft--;
        blades::Log("Mouse trace: moved %.0f %.0f, camera turn %.2f tilt %.2f degrees, looks along %.3f %.3f %.3f", dx, dy,
                    LoadFloat(base, camera + 100) * 57.29578, LoadFloat(base, camera + 104) * 57.29578,
                    LoadFloat(base, camera + 20), LoadFloat(base, camera + 24), LoadFloat(base, camera + 28));
    }
}
#endif
