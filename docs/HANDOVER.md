# Blades of Time recomp: handover notes

Short name: **BLADES** (switches `BLADES_*`, `blades.ini`, `blades.log`, `BladesRecomp.exe`, `BladesLauncher.exe`,
`BladesSetup.exe`, `GAME_BLADES` in `runtime/src/game.h`). Started on 25 Dec 2026 from the Viking: Battle for Asgard
recomp. Title ID 4B4E0838, Dagor engine, Squirrel scripts. Nothing is pushed until the user has built and checked it.

## The game's own functions we hook

| What | Where | Notes |
|---|---|---|
| Frame rate | `blades_fps.cpp`, sub_821C8AC8 (the game's 30 FPS limiter), sub_823F5EB0 (show a picture) | The world moves by real time, so any rate is the right speed |
| Field of view | `blades_fps.cpp`, sub_82145FD8 | The play camera's zoom, 1 / tan(half the width): 1.0 = 90 degrees. Cutscenes have their own camera |
| Mouse aim | `blades_fps.cpp`, sub_82143350 (camera update), sub_82142B90 (set turn and tilt, with limits) | camera+100 turn, +104 tilt, radians. Measured: 300 counts at sensitivity 50 = 19.8 degrees |
| Script lock | `blades_script.cpp`, sub_823692A8 and others | Two threads ran the menu's scripts at once |
| Fibers | `blades_script.cpp`, sub_8297F430, sub_8297F3D0; stacks in `kernel/threads.cpp` | Level streaming runs on one. Without them new games froze after the first fight |
| The game's fatal message | `blades_script.cpp`, sub_8227EAE8 | Written to the log |
| Text, prompts, scripts | `blades_data.cpp`, `prompts.cpp` | `xb2.vromfs.bin` is changed in a copy made at start. Scripts talk to the runtime through private codes of `get_utf8_char` (sub_8214D7E8) |
| Cheats | `blades_data.cpp` (HeroCheats, OneHitCheat) | Lines added to `hero.nut` and `walker_classes.nut` |
| Physics | `blades_fps.cpp`, sub_82514AB0 | Followed fixed steps, so she moved at half the frame rate; now steps with each frame |
| Motion blur, bloom, colour filter | `blades_data.cpp` (Blur, Picture), codes E7FA to E7FC | The scripts' own strengths, scaled. Each level's tint is a colour table (`postfxlut_...`); `postfxlut` is the plain one, mixed in through a free slot |
| Outfit, swords' look | `blades_data.cpp` (Outfit, Swords, OthersInStory, Copies, SceneModels), `prompts.cpp` codes E7F8 and E7F9 | The game's own `set_hero_model_number`. A model that is not in `preload_res.blk` for that number stops the game |
| Own colours | `launcher/customise.h`, `wardrobe.h`, `easel.h`, `gamefile.h`, `deflate.h`; `blades_custom.cpp`, `kernel/fs.cpp` | The launcher writes changed textures to `hdd/customise`; the runtime lays them over the texture pack as it is read |

## The character and weapon editor

- A changed texture must be a zlib stream of exactly the original's packed length, or the game rejects the pack.
- Outfit numbers: 0 base, 2 winter, 4 Skyguard, 5 dragon, 6 Zero, 7 Michelle. 1 and 3 were switched off by the
  developers and are not offered; their copy files (`hero_clone_summer`, `hero_clone_schoolgirl`) describe Zero's and
  Michelle's time rewind copies instead.
- One kind of sword is loaded at a time (`set_weapon_model_number`). A time rewind's copy (`CloneHeroChar`) sets it too,
  so it must wear the same look as she does. In 0.1.0 it didn't, and the game stopped at the next scene or change of weapon.
- As Zero or Michelle, story scenes still show Ayumi: they have no scene models of their own.

## The rage gauge

- The gauge the player fills with hits and spends on spells is the script variable `::hitCount` (4 = first seal, 10 = second,
  13 = a heal point), with `::combo1_available` and `::combo2_available` for the seals. `hero.rage` is a leftover that only
  Outbreak uses: filling it does nothing in the story. Spells must be unlocked at a shrine and only work in a fight.

## The launcher's and the F1 menu's look

Both have the same page (1920 x 1080 units), after the game's main menu, options and chapter screens.
`launcher/gameart.h` reads the artwork and letters from the player's disc when they start
(`game/extracted/ui`: `menu.ddsx`, `select.ddsx`, `logo.ddsx`, `fonts.1080.bin`); nothing of it is in the
repository, and without the files both draw plain shapes and use a system font. The launcher draws in
`launcher/menu_ui.h`, the F1 menu in `runtime/src/gpu/xenia_bridge.cpp` (`DrawSettings`; the letters go into
ImGui's font picture in `LoadGameLetters`). Change a position in both.

## Causes worth knowing for other recomps

- Over-bright picture: the game reads its exposure from a small k_8 resolve on the CPU, which needs a readback.
- Green and yellow patches at 4K: a texture read only at offset (0.5, 0.5) must not have it divided by the scale.
- A load that never starts: look at the generated import stubs for calls the game really makes (MmCreateKernelStack).

## Not checked yet

- Anything after the start of the second chapter; Outbreak; handheld PCs.
- Linux (the fiber code there has not been compiled).

## Working on it

- Edits in `thirdparty/xenia` are lost at the next CMake configure unless `patches/xenia-blades.patch` is made again
  (CRLF line endings).
- New game by script, with an existing save: `BLADES_AUTOPRESS_DELAY=6`,
  `BLADES_AUTOPRESS=A,WAIT:2,START,WAIT:17,A,WAIT:2,A,WAIT:2,A,WAIT:24,X,WAIT:0.3,X,...`; the fight starts at about 60 s.
- `BLADES_SCRIPT_LOG=1` writes the level scripts' messages and errors to the log, `BLADES_THREAD_REPORT=1` what every thread
  waits for.
