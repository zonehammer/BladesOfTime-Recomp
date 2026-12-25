// Blades of Time: the engine's script interpreter (Squirrel).
//
// The menu's interpreter is used by two threads with nothing between them: the game thread
// updates the menu every frame while the loading thread reads a level's settings through the
// same one. Both push onto one stack, and once in over a hundred starts the game stopped on
// its own check ("could not create INSTANCE of DaGuiObject"). Each side's whole piece of work
// now holds a lock. The wait has a limit, so it can never freeze the game.
// BLADES_NO_SCRIPT_LOCK=1 turns it off; BLADES_SCRIPT_TRACE=1 records who uses what.
#include "game.h"

#if GAME_BLADES
#include "log.h"
#include "os.h"

#include "ppc_context.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <mutex>

namespace
{
    struct Use
    {
        std::atomic<uint32_t> vm{ 0 }, owner{ 0 }, from{ 0 };
        std::atomic<int> depth{ 0 };
        std::atomic<uint32_t> threads[4] = {};
    };
    Use s_use[16];
    std::atomic<int> s_overlaps{ 0 };

    bool Tracing()
    {
        static const bool on = std::getenv("BLADES_SCRIPT_TRACE") != nullptr;
        return on;
    }

    Use* Find(uint32_t vm)
    {
        for (auto& u : s_use)
        {
            uint32_t v = u.vm.load();
            if (v == vm)
                return &u;
            if (!v && (u.vm.compare_exchange_strong(v, vm) || v == vm))
                return &u;
        }
        return nullptr;
    }

    struct Scope
    {
        Use* use = nullptr;
        Scope(uint32_t vm, uint32_t lr, const char* what, uint32_t sp, uint8_t* base)
        {
            if (!Tracing() || !(use = Find(vm)))
                return;
            uint32_t me = uint32_t(blades::os::CurrentHostThreadId());
            for (auto& t : use->threads)
            {
                uint32_t v = t.load();
                if (v == me)
                    break;
                if (!v && t.compare_exchange_strong(v, me))
                {
                    blades::Log("Script: interpreter %08X used by thread %u (%s from %08X)", vm, me, what, lr);
                    break;
                }
            }
            // After a second thread has come in: every change of thread, with the callers.
            if (use->threads[1].load() && use->owner.load() != me)
            {
                static std::atomic<int> count{ 0 };
                if (count++ < 400)
                {
                    char text[160];
                    int n = 0;
                    for (int i = 0; i < 12 && sp >= 0x70000000 && n < 140; i++)
                    {
                        sp = PPC_LOAD_U32(sp);
                        if (sp < 0x70000000 || sp >= 0x80000000)
                            break;
                        n += std::snprintf(text + n, sizeof(text) - n, " %08X", PPC_LOAD_U32(sp - 8));
                    }
                    text[n] = 0;
                    blades::Log("Script: %08X now thread %u (%s from %08X)%s", vm, me, what, lr, text);
                }
            }
            if (use->depth.fetch_add(1) > 0 && use->owner.load() != me && s_overlaps++ < 40)
                blades::Log("Script: OVERLAP in interpreter %08X: thread %u (%s from %08X) while thread %u is inside (from %08X)",
                            vm, me, what, lr, use->owner.load(), use->from.load());
            use->owner = me;
            use->from = lr;
        }
        ~Scope()
        {
            if (use)
                use->depth--;
        }
    };
}

#define SCRIPT_HOOK(name, what)                                    \
    extern "C" void __imp__##name(PPCContext& ctx, uint8_t* base); \
    PPC_FUNC(name)                                                 \
    {                                                              \
        Scope scope(ctx.r3.u32, uint32_t(ctx.lr), what, ctx.r1.u32, base);           \
        __imp__##name(ctx, base);                                  \
    }

namespace
{
    std::recursive_timed_mutex s_scriptLock;

    struct Lock
    {
        bool held = false;
        Lock(const char* what)
        {
            static const bool off = std::getenv("BLADES_NO_SCRIPT_LOCK") != nullptr;
            if (off)
                return;
            static std::once_flag once;
            std::call_once(once, [] { blades::Log("Script: the game and loading threads take turns in the interpreter"); });
            if (s_scriptLock.try_lock())
            {
                held = true;
                return;
            }
            static std::atomic<uint32_t> waits{ 0 };
            uint32_t n = ++waits;
            if (!(n & (n - 1)))
                blades::Log("Script: %s waited for the other thread (%u times so far)", what, n);
            held = s_scriptLock.try_lock_for(std::chrono::milliseconds(500));
            if (!held)
                blades::Log("Script: %s went on after 500 ms without its turn", what);
        }
        ~Lock()
        {
            if (held)
                s_scriptLock.unlock();
        }
    };
}

#define SCRIPT_LOCK(name, what)                                    \
    extern "C" void __imp__##name(PPCContext& ctx, uint8_t* base); \
    PPC_FUNC(name)                                                 \
    {                                                              \
        Lock lock(what);                                           \
        __imp__##name(ctx, base);                                  \
    }

SCRIPT_LOCK(sub_82356300, "the menu update")        // game thread, a whole frame's update
SCRIPT_LOCK(sub_8213DE78, "the level settings")     // loading thread
SCRIPT_LOCK(sub_821353F8, "a level object")         // loading thread
SCRIPT_LOCK(sub_8236A9C8, "a script value")         // SquirrelObject: read a value,
SCRIPT_LOCK(sub_8236A048, "a script assignment")    // copy one
SCRIPT_LOCK(sub_82369FB8, "a script release")       // and let it go

SCRIPT_HOOK(sub_823665D0, "push string")
SCRIPT_HOOK(sub_823681F0, "get")
SCRIPT_HOOK(sub_823692A8, "create instance")
SCRIPT_HOOK(sub_8236BCC0, "create native instance")
SCRIPT_HOOK(sub_823686F0, "call")
SCRIPT_HOOK(sub_823685C8, "push object")
#endif
