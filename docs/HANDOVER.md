# Blades of Time recomp: handover notes

Short name: **BLADES** (switches `BLADES_*`, `blades.ini`, `blades.log`, `BladesRecomp.exe`, `BladesLauncher.exe`,
`BladesSetup.exe`, `GAME_VBFA` in `runtime/src/game.h`). Started on 24 Dec 2026 from the Quantum Theory recomp.
Title ID 4B4E0838. Nothing is pushed until the user has built and checked it.

## The game's own functions we hook

| What | Where | Notes |
|---|---|---|
| Rate and step | `blades_fps.cpp`, sub_827E3CD8 | The world moves by 1 / rate a frame, so the rate follows the chosen FPS (never below 30) |
| Show a picture | `blades_fps.cpp`, sub_82197420 | Once a frame |
| Stick to camera | `blades_fps.cpp`, sub_82631208 | Its curve depends on the step: worked out as at 30 FPS |
| Mouse aim | `blades_fps.cpp`, sub_8262E9F0 (turn), sub_8262EB48 (tilt) | Angle = number x camera+68 x 8 or 4, radians. Measured: 500 counts at sensitivity 50 = 33.0 degrees, at 40 and 240 FPS |
| Field of view | `blades_camera.cpp`, sub_82176750, sub_825E7888 | Widened for the call, then put back |
| Job workers | `blades_jobs.cpp`, sub_825CAD90 | The game's loop never rests; ours sleeps until sub_825CA250 / sub_825CA650 |
| GPU wait | `gpu_wait.cpp`, sub_821D9410 called from 0x821EFEB4 | Sleeps instead of spinning. `BLADES_GPU_WAIT=0` turns this and the workers' sleep off |
| Text | `blades_text.cpp` | GLOBALS.TXT is changed as it is read; the messages keep the file's size |
| Sound without drop-outs | `blades_sound.cpp`, sub_821C34C8, sub_821C3978 | Two packets queued for every frame played; merged wake-ups used to lose some. Check with `BLADES_AUDIO_DUMP=<file>` (the mix as raw floats) |
| Button icons | `blades_prompt_icons.h`, `prompts.cpp` | The game's sheets are found by hash and redrawn |
| Cheats | `blades_cheats.cpp`, sub_8273E1A8 (the game's update), sub_8264DC40 (a hit costs health) | The switches of the game's own debug menu |

The game's debug menu is still in it: names from 82849480 (64 bytes each), on / off at 8288B180 + number x 24 + 4,
built by sub_82786628. Free camera (85), difficulty and checkpoint switches are there too.

CPU use in the first village at 720p, 40 FPS: 5.2 cores before the two waits, 1.4 after. The one core left is
Xenia's command processor waiting for the flip (WAIT_REG_MEM).

## Two causes worth knowing for other recomps

- Glowing scenery: Xenia ignored SQ_INTERPOLATOR_CNTL param_shade (flat interpolators).
- "Corrupted Game Data": overlapped file reads must answer STATUS_PENDING.

## Not checked yet

- START did nothing on the title screen in 2 test runs in a row on 24 Dec 2026 (no reaction to any later button
  either). It didn't happen in the 8 launches made to repeat it. Cause unknown; those logs weren't kept.
- Skip intro ends `sega.usm`; the three still logos after it (Creative Assembly, CRIWARE, Dolby) aren't skipped.
- The mouse has only been tested with simulated movement (`BLADES_AUTOPRESS` MOUSE steps).
- Cheats in a fight: god mode, one-hit kills and throwing weapons (seen working: the rage bar stays full).
- Fighting and jumping above 30 FPS, lip-sync, the big battles, the button games' large icons, Linux.

## Working on it

- Edits in `thirdparty/xenia` are lost at the next CMake configure unless `patches/xenia-blades.patch` is made again
  (CRLF line endings).
- `BLADES_AUTOPRESS_DELAY=20 BLADES_AUTOPRESS=START,WAIT:1,A,WAIT:1,A,WAIT:9,...` reaches the first village at about 38 s.
  The title screen takes buttons from about 18 s.
