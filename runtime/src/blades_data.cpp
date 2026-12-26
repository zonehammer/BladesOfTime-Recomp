// Blades of Time's packed scripts, screens and texts (xb2.vromfs.bin), changed as the game
// opens it: a changed copy is written to the cache folder and the game reads that one. The
// disc's file is never touched.
//
// The file: "VRFSX360", the size unpacked and packed (big-endian), one zlib stream. Unpacked:
// the offset and count of the names' table, then of the files' table ({ offset, size } each).
// A changed file goes at the end, so nothing else moves.
#include "game.h"
#if GAME_BLADES
#include "blades_data.h"
#include "blades_text.h"
#include "log.h"
#include "options.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace blades::renderer
{
    bool Inflate(const uint8_t* data, size_t size, std::vector<uint8_t>& out, size_t outSize);   // xenia_bridge.cpp
}

namespace blades::data
{
    namespace
    {
        uint32_t Get32(const uint8_t* p) { return uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
        void Put32(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24), p[1] = uint8_t(v >> 16), p[2] = uint8_t(v >> 8), p[3] = uint8_t(v); }

        int ReplaceAll(std::string& s, const std::string& from, const std::string& to)
        {
            int n = 0;
            for (size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size(), n++)
                s.replace(i, from.size(), to);
            return n;
        }

        // A line of the table: "id";"English";"Russian";...
        int NeutralWords(std::string& csv)
        {
            int n = 0;
            for (auto& m : text::kMessages)
            {
                const std::string start = std::string("\n\"") + m.id + "\";";
                const size_t at = csv.find(start);
                if (at == std::string::npos)
                {
                    Log("Text: the game has no \"%s\"", m.id);
                    continue;
                }
                size_t end = csv.find('\n', at + 1);
                if (end == std::string::npos)
                    end = csv.size();
                else if (csv[end - 1] == '\r')
                    end--;
                std::string line = start.substr(0, start.size() - 1);
                for (const char* say : m.say)
                    line += std::string(";\"") + say + "\"";
                csv.replace(at, end - at, line);
                n++;
            }
            for (auto& w : text::kWords)
                n += ReplaceAll(csv, w.from, w.to);
            return n;
        }

        // Straight on after START: there is one place for the saves, so nothing to choose.
        int NoStorageQuestion(std::string& nut)
        {
            const size_t in = nut.find("function onSignedIn()");
            const size_t at = in == std::string::npos ? in : nut.find("askChooseDevice(\"xbox360/questionSelectDevice\",\"Yes\", \"No\")", in);
            const size_t end = in == std::string::npos ? in : nut.find("function doSignIn()", in);
            if (at == std::string::npos || at > end)
                return 0;
            nut.replace(at, std::strlen("askChooseDevice(\"xbox360/questionSelectDevice\",\"Yes\", \"No\")"), "doSelectDevice()");
            return 1;
        }

        // The controls screen: a second layout for the disc's own picture of a PlayStation pad,
        // shown instead of the first when those buttons are wanted (PickPad). The game loads the
        // other picture only, by its name; prompts.cpp puts this one in its place.
        int PlayStationPad(std::string& blk)
        {
            const char* const kBegin = "  pic { id:t='bkg';";
            const size_t begin = blk.find(kBegin), end = blk.find("  navBar {");
            if (begin == std::string::npos || end == std::string::npos || begin > end)
                return 0;
            static const char* kOpen = "tdiv { class:t='controlsHelp'; position:t='absolute'; pos:t='0,0'; size:t='pw,ph'; ";
            const std::string first = blk.substr(begin, end - begin);
            std::string second = "  pic { position:t='absolute'; size:t='pw,ph'; background-image:t='controls_screen_360*';}\n";
            // Where the lines on that picture end, on a 1920x1080 screen.
            static const struct { const char* id; bool right; int x, y, wide; } kLabels[] = {
                { "select", true, 930, 239, 0 },   { "l2", true, 564, 305, 0 },        { "l1", true, 564, 421, 558 },
                { "du", true, 514, 651, 0 },       { "dl", true, 514, 718, 0 },        { "dd", true, 514, 786, 0 },
                { "dr", true, 514, 852, 0 },       { "ls", true, 890, 856, 0 },        { "start", false, 1055, 239, 0 },
                { "r2", false, 1441, 305, 480 },   { "r1", false, 1441, 421, 480 },    { "triangle", false, 1487, 537, 430 },
                { "circle", false, 1487, 605, 430 }, { "cross", false, 1487, 718, 430 }, { "square", false, 1487, 786, 430 },
                { "rs", false, 1100, 856, 780 },
            };
            for (auto& l : kLabels)
            {
                second += std::string("  text_area_") + (l.right ? "r" : "l") + "{ pos='" + std::to_string(l.x) + "/1920*pw" + (l.right ? "-w," : ",") +
                          std::to_string(l.y) + "/1080*ph'; text='#controls_tip/" + l.id + "'";
                if (l.wide)
                    second += "; width:t='" + std::to_string(l.wide) + "/1920*pw-1@bw*1@isWide'";
                second += "}\n";
            }
            second += "  Button_dummy { btnName:t='R3'; pos:t='1100/1920*pw-1.1w,856/1080*ph-0.1h'; position:t='absolute'; ButtonImg{}}\n";
            blk.replace(begin, end - begin, std::string(kOpen) + "id:t='controls_pad_1'\n" + first + "}\n" +
                                            kOpen + "id:t='controls_pad_2'; display:t='hide'\n" + second + "}\n");
            return 1;
        }
        // Which layout, as the screen opens.
        const char* const kPickPad = "\r\n    local ps_pad = ::get_utf8_char(0xE7F0) == \"1\"\r\n"
                                     "    guiScene[\"controls_pad_1\"].show(!ps_pad)\r\n    guiScene[\"controls_pad_2\"].show(ps_pad)";
        int PickPad(std::string& nut)
        {
            const size_t in = nut.find("  function onControls(obj)"), at = in == std::string::npos ? in : nut.find('{', in);
            if (at == std::string::npos)
                return 0;
            nut.insert(at + 1, kPickPad);
            return 1;
        }

        // ---- Cheats ----
        // The scripts ask as they go whether one is on (get_utf8_char, prompts.cpp), so they work
        // at once. God mode and one-hit kills stand beside the game's own hidden switches for them.
        const char* const kCheats =
            "function recomp_on(n) { return ::get_utf8_char(0xE7F0 + n) == \"1\" }\r\n"
            "function recomp_cheats(h)\r\n"
            "{\r\n"
            "  if (h.native.isDead() || h.native.state.life <= 0)\r\n"
            "    return;\r\n"
            "  if (::recomp_on(1) && h.native.state.life < h.native.maxLife)\r\n"
            "    h.native.state.life = h.native.maxLife;\r\n"
            "  if (::recomp_on(3) && h.rage < h.max_rage)\r\n"
            "    h.rage = h.max_rage.tofloat();\r\n"
            "  if (::recomp_on(4) && h.extWeapon && h.extWeapon.weapon && !h.extWeapon.weapon.infiniteAmmo &&\r\n"
            "      h.extWeapon.weapon.maxBullets > 0 && h.extWeapon.weapon.numBullets < h.extWeapon.weapon.maxBullets)\r\n"
            "    h.extWeapon.weapon.numBullets = h.extWeapon.weapon.maxBullets;\r\n"
            "  if (::recomp_on(5) && ::regen_count < 3)\r\n"
            "    ::regen_count = 3;\r\n"
            "  local t = ::timingMark;\r\n"
            "  if (::recomp_on(6) && t && !t.useWindOff && t.timeFromStop >= 0 && t.timeFromStop < t.coolDown)\r\n"
            "    t.timeFromStop = t.coolDown;\r\n"
            "}\r\n"
            // The gauge she fills and spends is the count of her hits (::hitCount), not "rage", which
            // only Outbreak reads. One short of full: the hit that fills it earns a heal point, and
            // that is left to the player. The moves it gives are those she has learnt, and only in
            // a fight, as in the game's own inc_combo_count.
            "function recomp_rage(h)\r\n"
            "{\r\n"
            "  if (h != ::mainHero || !::recomp_on(3))\r\n"
            "    return;\r\n"
            "  if (::hitCount < ::REGEN_USE_COUNT - 1)\r\n"
            "    ::hitCount = ::REGEN_USE_COUNT - 1;\r\n"
            "  if (!::combat_mode)\r\n"
            "    return;\r\n"
            "  if ((h.ComboLevel & (4 | 16 | 32 | 128)) || ::is_ability_actived(::slide_attack_ability_id))\r\n"
            "    ::combo1_available = true;\r\n"
            "  if (h.ComboLevel & (2 | 8 | 64 | 256))\r\n"
            "    ::combo2_available = true;\r\n"
            "}\r\n\r\n";
        int HeroCheats(std::string& nut)
        {
            const size_t hero = nut.find("class CharacterHero extends CharacterBaseHero");
            const size_t at = hero == std::string::npos ? hero : nut.find("if(cachedOrigin.y < ::default_death_trigger_height", hero);
            if (at == std::string::npos)
                return 0;
            nut.insert(at, "if (this == ::mainHero) ::recomp_cheats(this);\r\n    ");
            const int god = ReplaceAll(nut, "::isGodMode()", "(::isGodMode() || ::recomp_on(1))");
            const int rage = ReplaceAll(nut, "      update_combo_count(dt);", "      update_combo_count(dt);\r\n      ::recomp_rage(this);");
            nut.insert(nut.find("class CharacterHero extends CharacterBaseHero"), kCheats);
            return 1 + god + rage;
        }
        int OneHitCheat(std::string& nut) { return ReplaceAll(nut, "::isDevastation()", "(::isDevastation() || ::recomp_on(2))"); }

        // ---- Customise ----
        // The chosen outfit is put on as the game's own book and story do it (set_hero_model_number,
        // which loads it), each time she is made: at every level and checkpoint. The save keeps
        // the game's own choice beside it, for when ours is turned off. In the story's dragon
        // part (m_5), behind the main menu and in Outbreak the game decides.
        const char* const kOutfit =
            "function recomp_share(n) { return (::get_utf8_char(0xE7FA + n)[0] - 48) / 20.0 }\r\n"
            "function recomp_pick(n) { return ::get_utf8_char(0xE7F8 + n)[0] - 48 }\r\n"
            "function recomp_wear(game)\r\n"
            "{\r\n"
            "  local n = ::recomp_pick(0);\r\n"
            "  if (::isOutbreakMode() || ::check_point == \"menu\" || (game == 5 && ::current_level_name == \"m_5\"))\r\n"
            "    return game;\r\n"
            "  local blk = ::get_global_data_block();\r\n"
            "  local own = blk.getInt(\"recomp_own_model\", -1);\r\n"
            "  if (own < 0 || game != blk.getInt(\"recomp_worn_model\", -1))\r\n"
            "    own = game;\r\n"
            "  local wear = (n < 1 || n > 6) ? own : [0, 2, 4, 5, 6, 7][n - 1];\r\n"
            "  if (n > 0 || blk.getInt(\"recomp_own_model\", -1) >= 0)\r\n"
            "  {\r\n"
            "    blk.setInt(\"recomp_own_model\", n > 0 ? own : -1);\r\n"
            "    blk.setInt(\"recomp_worn_model\", n > 0 ? wear : -1);\r\n"
            "  }\r\n"
            "  return wear;\r\n"
            "}\r\n\r\n";
        int Outfit(std::string& nut)
        {
            const std::string make = "function create_hero(tm, camera_dir = null)", change = "function set_hero_model(model_index)";
            const size_t in = nut.find(make), later = nut.find(change);
            const size_t at = in == std::string::npos ? in : nut.find('{', in), to = later == std::string::npos ? later : nut.find('{', later);
            if (at == std::string::npos || to == std::string::npos || to < at)
                return 0;
            nut.insert(to + 1, "\r\n  model_index = ::recomp_wear(model_index);");
            nut.insert(at + 1, "\r\n  if (camera_dir == null)\r\n  {\r\n    local wear = ::recomp_wear(::get_hero_model_number());\r\n"
                               "    if (wear != ::get_hero_model_number())\r\n      ::set_hero_model_number(wear);\r\n  }");
            nut.insert(in, kOutfit);
            return 1;
        }
        bool s_others = false;   // started with Zero or Michelle chosen
        // The game has no story scenes for Zero and Michelle as the hero: Ayumi plays her own part
        // in those, with the katanas where Zero's sword has no copy for scenes. The copy of the
        // hero that a time rewind leaves behind is the hero they play as.
        int OthersInStory(std::string& nut)
        {
            int n = 0;
            for (const char* who : { "zero", "michelle" })
            {
                const size_t at = nut.find(std::string("cs_blk = \"") + who + "_cs_base\"");
                const size_t copy = at == std::string::npos ? at : nut.find("tr_blk = \"clone_ayumi_base\"", at);
                if (copy == std::string::npos)
                    return 0;
                nut.replace(copy, std::strlen("tr_blk = \"clone_ayumi_base\""), std::string("tr_blk = \"recomp_clone_") + who + "\"");
                nut.replace(at, std::strlen("cs_blk = \"\"") + std::strlen(who) + std::strlen("_cs_base"), "cs_blk = \"ayumi_cs_base\"");
                n++;
            }
            n += ReplaceAll(nut, "  return res + \"_cs_weapon\";", "  return (::get_hero_model_number() == 6 ? \"katana\" : res) + \"_cs_weapon\";");
            return n;
        }
        // The files of two costumes the game leaves out describe their copies.
        int Copies(std::string& nut)
        {
            nut += "\r\nchars.recomp_clone_zero <- delegate chars.clone_hero_base:\r\n{\r\n  anim=\"gameData/characters/hero_clone_summer\"\r\n}\r\n"
                   "chars.recomp_clone_michelle <- delegate chars.clone_hero_base:\r\n{\r\n  anim=\"gameData/characters/hero_clone_schoolgirl\"\r\n}\r\n";
            return 1;
        }
        int CopyOf(std::string& blk, const char* costume, const char* who)
        {
            return s_others ? ReplaceAll(blk, std::string("resource:t=\"main_character_clone_") + costume + "\"", std::string("resource:t=\"") + who + "\"") +
                                  ReplaceAll(blk, "\nfastPhysRes:t=", "\n//fastPhysRes:t=")   // that is her hair's
                            : 0;
        }
        // What is loaded with each hero (by number) for those scenes. Ayumi's scene model also
        // needs her base costume, and the katanas': they stay loaded, but only for a game started as one of the two.
        int SceneModels(std::string& blk)
        {
            if (s_others)
                for (const char* list : { "\n__common {", "\n__menu {" })
                {
                    const size_t in = blk.find(list), at = in == std::string::npos ? in : blk.find("grp:t=\"ayumi_equipment.grp\"", in);
                    if (at != std::string::npos)
                        blk.insert(at, "grp:t=\"ayumi_base.grp\"\n  grp:t=\"weapon_katana.grp\"\n  ");
                }
            auto swap = [&](const char* list, const char* from, const char* to) {
                const size_t at = blk.find(list), end = at == std::string::npos ? at : blk.find('}', at), line = at == std::string::npos ? at : blk.find(from, at);
                if (line == std::string::npos || line > end)
                    return 0;
                blk.replace(line, std::strlen(from), to);
                return 1;
            };
            return swap("__hero_cs_models {", "single:t=\"zero_cs.grp\"", "grp:t=\"ayumi_cs_base_char.grp\"") +
                   swap("__hero_cs_models {", "grp:t=\"michelle_cs.grp\"", "grp:t=\"ayumi_cs_base_char.grp\"") +
                   swap("__weapon_cs_models {", "grp:t=\"weapon_sword_zero.grp\"", "grp:t=\"weapon_katana_cs_weapon.grp\"");
        }
        // The game takes the dragon form off outside its level, unless it is the chosen one.
        int KeepDragon(std::string& nut) { return ReplaceAll(nut, "if(hmodel == 5 && ", "if(hmodel == 5 && ::recomp_pick(0) != 4 && "); }
        // Only the look: what the swords do is that of the ones she carries. Zero has his own.
        // The game keeps one kind of sword loaded, and the copies a time rewind leaves make theirs
        // the same way she does. So all of them wear the look she was made with: a copy with the
        // swords she carries had hers put away, and the game stopped when it next needed them.
        const char* const kSwords =
            "recomp_sword_look <- 0;\r\n"
            "function recomp_sword(item)\r\n"
            "{\r\n"
            "  local n = ::recomp_sword_look;\r\n"
            "  if (n < 1 || n > 9 || ::isOutbreakMode())\r\n"
            "    return item;\r\n"
            "  local name = [\"sword0\", \"sword1\", \"sword2\", \"sword3\", \"sword4\", \"sword5\", \"sword6\", \"sword7\", \"sword_vicar\"][n - 1];\r\n"
            "  return (name in ::collectionItems) ? ::collectionItems[name] : item;\r\n"
            "}\r\n\r\n";
        int Swords(std::string& nut)
        {
            const std::string init = "function initWeaponFromItem(item, hmodel)";
            size_t at = nut.find(init);
            const size_t hero = at == std::string::npos ? at : nut.rfind("\nclass ", at);
            at = at == std::string::npos ? at : nut.find('{', at);
            const std::string again = "function reinitWeapons()";
            size_t back = nut.find(again);
            const size_t open = back == std::string::npos ? back : nut.find('{', back);
            if (hero == std::string::npos || at == std::string::npos || open == std::string::npos || at > open)
                return 0;
            // The book's way in takes the same path, with who she is now.
            nut.insert(open + 1, "\r\n    if (::slotEquipped[::equip_slot_weapon] in ::collectionItems)\r\n"
                                 "      initWeaponFromItem(::collectionItems[::slotEquipped[::equip_slot_weapon]], ::get_hero_model_number());\r\n    return;");
            nut.insert(at + 1, "\r\n    if (!::is_multiplayer)\r\n    {\r\n      if (this == ::mainHero && !baseWeapon)\r\n"
                               "        ::recomp_sword_look = ::recomp_pick(1);\r\n      item = ::recomp_sword(item);\r\n"
                               "      hmodel = ::get_hero_model_number();\r\n    }");
            nut.insert(hero + 1, kSwords);
            return 1;
        }

        // ---- The picture: how strong the game's motion blur, bloom and colour effects are ----
        // 0 = none, 20 = as designed (codes E7FA to E7FC).
        // The colours of a level are a table each (postfxlut_...) the picture goes through; up to
        // three are mixed: the level's, a zone's and an effect's. "postfxlut" changes nothing.
        const char* const kPicture =
            "recomp_blur <- -1;\r\n"
            "function recomp_set_fx(s)\r\n"
            "{\r\n"
            "  local blur = ::recomp_share(0), bloom = ::recomp_share(1), tint = ::recomp_share(2);\r\n"
            "  if (blur != ::recomp_blur)\r\n"
            "  {\r\n"
            "    if (::recomp_blur >= 0)\r\n"
            "      ::set_default_motion_blur();\r\n"
            "    ::recomp_blur = blur;\r\n"
            "  }\r\n"
            "  if (bloom < 1 || tint < 1)\r\n"
            "  {\r\n"
            "    s = DemonPostFxSettings(s);\r\n"
            "    s.hdrGlowPower = s.hdrGlowPower * bloom;\r\n"
            "    s.hdrStarPowerMul = s.hdrStarPowerMul * bloom;\r\n"
            "    local w = s.lutWeights;\r\n"
            "    local free = w.g <= 0 ? 1 : w.b <= 0 ? 2 : 0;\r\n"
            "    if (tint < 1 && free)\r\n"
            "    {\r\n"
            "      setLutTex(free, \"postfxlut\");\r\n"
            "      s.lutWeights = free == 1 ? ::Color3(w.r * tint, 1 - tint, w.b * tint) : ::Color3(w.r * tint, w.g * tint, 1 - tint);\r\n"
            "    }\r\n"
            "  }\r\n"
            "  ::postfx.set_demon_settings(s);\r\n"
            "}\r\n\r\n";
        int Picture(std::string& nut)
        {
            const size_t at = nut.find("function updateScreenFXZone(dt)");
            if (at == std::string::npos || !ReplaceAll(nut, "::postfx.set_demon_settings(result);", "::recomp_set_fx(result);"))
                return 0;
            nut.insert(at, kPicture);
            return 1;
        }
        // The dash and the flight through a tunnel smear the whole picture outwards.
        int Blur(std::string& nut)
        {
            ReplaceAll(nut, "\r\n::set_default_motion_blur();", "\r\n::set_default_motion_blur();\r\nloadLutTex(\"postfxlut\");");   // for recomp_set_fx
            int n = 0;
            for (const char* limit : { "Point3(0.7, 0.7, 0.7)", "Point3(0, 0, 0.5)", "Point3(2, 2, 2)" })
                n += ReplaceAll(nut, std::string("::postfx.setMotionBlurSpeedLimit(::") + limit + ");",
                                std::string("::postfx.setMotionBlurSpeedLimit(::") + limit + " * ::recomp_share(0));");
            n += ReplaceAll(nut, "::Point3(0.001*0.75, 0.001, 0.005), 0.15, 0.15)", "::Point3(0.001*0.75, 0.001, 0.005) * ::recomp_share(0), 0.15 * ::recomp_share(0), 0.15 * ::recomp_share(0))");
            return n;
        }

        struct Change { const char* file; const char* what; std::function<int(std::string&)> apply; };
        const std::vector<Change>& Changes()
        {
            static const std::vector<Change> changes = {
                { "lang\\xb2_specific_xbox360.csv", "messages in neutral words", NeutralWords },
                { "scripts\\common\\hero.nut", "cheats for the hero", HeroCheats },
                { "scripts\\common\\hero.nut", "the swords' look", Swords },
                { "scripts\\common\\library.nut", "the outfit", Outfit },
                { "scripts\\common\\library.nut", "Zero and Michelle in the story", OthersInStory },
                { "scripts\\common\\characters.nut", "Zero's and Michelle's copies", Copies },
                { "gamedata\\characters\\hero_clone_summer.blk", "Zero's copy", [](std::string& s) { return CopyOf(s, "summer", "zero"); } },
                { "gamedata\\characters\\hero_clone_schoolgirl.blk", "Michelle's copy", [](std::string& s) { return CopyOf(s, "schoolgirl", "michelle"); } },
                { "config\\preload_res.blk", "Ayumi for the story's scenes", SceneModels },
                { "scripts\\levels\\common.nut", "the dragon form stays on", KeepDragon },
                { "scripts\\levels\\common.nut", "motion blur's strength", Blur },
                { "scripts\\common\\screen_fx.nut", "bloom and colour effects", Picture },
                { "scripts\\common\\walker_classes.nut", "cheats for the enemies", OneHitCheat },
                { "gui\\menu\\controls.blk", "a PlayStation pad's layout", PlayStationPad },
                { "scripts\\gui\\menu\\mainmenu.nut", "picks the pad", PickPad },
                { "scripts\\gui\\hud\\hud.nut", "picks the pad", PickPad },
                { "scripts\\gui\\dagui.nut", "storage question answered", NoStorageQuestion },
            };
            return changes;
        }

        // BLADES_SCRIPT_LOG=1 (for developers): the scripts' own messages and what their update
        // trips over go to our log, a character at a time through get_utf8_char (prompts.cpp).
        int ScriptLog(std::string& nut)
        {
            int n = ReplaceAll(nut, "::dagor.debug(", "::recomp_log(") + ReplaceAll(nut, "dagor.debug(", "::recomp_log(");
            n += ReplaceAll(nut, "  ::updateScreenFXZone(dt);\r\n  ::statistics.update(dt);\r\n  cutscene.update(dt);",
                "  try { ::updateScreenFXZone(dt); } catch (e) { ::recomp_log(\"ERROR screen: \" + e); throw e; }\r\n"
                "  try { ::statistics.update(dt); } catch (e) { ::recomp_log(\"ERROR statistics: \" + e); throw e; }\r\n"
                "  try { cutscene.update(dt); } catch (e) { ::recomp_log(\"ERROR cutscene: \" + e); throw e; }");
            if (n)
                nut.insert(0,
                    "function recomp_log(s)\r\n{\r\n  if (!(\"get_utf8_char\" in getroottable()))\r\n    return;\r\n"
                    "  s = \"\" + s;\r\n  foreach (c in s)\r\n    ::get_utf8_char(0xE800 + (c & 255));\r\n  ::get_utf8_char(0xE800);\r\n}\r\n");
            return n;
        }

        bool Patch(std::vector<uint8_t>& raw)
        {
            const uint32_t names = Get32(&raw[0]), count = Get32(&raw[4]), files = Get32(&raw[8]);
            if (uint64_t(names) + uint64_t(count) * 4 > raw.size() || uint64_t(files) + uint64_t(count) * 8 > raw.size())
                return false;
            int done = 0;
            std::vector<Change> changes = Changes();
            std::vector<std::string> scripts;
            if (std::getenv("BLADES_SCRIPT_LOG"))
            {
                for (uint32_t i = 0; i < count; i++)
                    if (const uint32_t name = Get32(&raw[names + i * 4]); name < raw.size())
                        if (std::string s(reinterpret_cast<const char*>(&raw[name])); s.size() > 4 && !s.compare(s.size() - 4, 4, ".nut") &&
                            (s.find("\\levels\\") != std::string::npos || s == "scripts\\common\\cutscenes.nut"))
                            scripts.push_back(std::move(s));
                for (auto& s : scripts)
                    changes.push_back({ s.c_str(), nullptr, ScriptLog });
            }
            for (auto& change : changes)
            {
                bool found = false;
                for (uint32_t i = 0; i < count && !found; i++)
                {
                    const uint32_t name = Get32(&raw[names + i * 4]);
                    if (name >= raw.size() || std::strncmp(reinterpret_cast<const char*>(&raw[name]), change.file, raw.size() - name))
                        continue;
                    found = true;
                    uint8_t* entry = &raw[files + i * 8];
                    const uint32_t at = Get32(entry), size = Get32(entry + 4);
                    if (uint64_t(at) + size > raw.size())
                        return false;
                    std::string body(reinterpret_cast<const char*>(&raw[at]), size);
                    const int n = change.apply(body);
                    if (change.what)
                        Log("Data: %s: %s (%d)", change.file, change.what, n);
                    if (!n)
                        continue;
                    Put32(entry, uint32_t((raw.size() + 15) & ~size_t(15)));
                    Put32(entry + 4, uint32_t(body.size()));
                    raw.resize((raw.size() + 15) & ~size_t(15));
                    raw.insert(raw.end(), body.begin(), body.end());
                    raw.push_back(0);
                    done++;
                }
                if (!found)
                    Log("Data: %s isn't in the game's data", change.file);
            }
            return done > 0;
        }

        // A zlib stream of the bytes as they are.
        std::vector<uint8_t> Store(const std::vector<uint8_t>& raw)
        {
            std::vector<uint8_t> out = { 0x78, 0x01 };
            out.reserve(raw.size() + raw.size() / 65535 * 5 + 32);
            for (size_t i = 0; i < raw.size(); i += 65535)
            {
                const uint32_t n = uint32_t(std::min<size_t>(65535, raw.size() - i));
                const uint8_t head[5] = { uint8_t(i + n == raw.size()), uint8_t(n), uint8_t(n >> 8), uint8_t(~n), uint8_t(~n >> 8) };
                out.insert(out.end(), head, head + 5);
                out.insert(out.end(), raw.begin() + i, raw.begin() + i + n);
            }
            uint32_t a = 1, b = 0;
            for (size_t i = 0; i < raw.size();)
            {
                for (const size_t end = std::min(raw.size(), i + 5552); i < end; i++)
                    a += raw[i], b += a;
                a %= 65521, b %= 65521;
            }
            const uint32_t sum = b << 16 | a;
            for (int k = 24; k >= 0; k -= 8)
                out.push_back(uint8_t(sum >> k));
            return out;
        }
    }

    // The pack: "DxP2", a version; { offset, count } of the names' table, of the DDSx headers
    // (32 bytes each) and of the data's records ({ offset, 0, -1, size packed }), the offsets
    // from byte 16; each texture is a zlib stream.
    static std::filesystem::path s_gameDir;
    bool PackedTexture(const char* name, std::vector<uint8_t>& out, size_t size)
    {
        std::ifstream in(s_gameDir / "res" / "texpack" / "xb2.tex.dxp.bin", std::ios::binary);
        std::vector<uint8_t> head(48);
        if (!in.read(reinterpret_cast<char*>(head.data()), 48) || std::memcmp(head.data(), "DxP2", 4))
            return false;
        const uint32_t count = Get32(&head[8]), end = Get32(&head[12]) + 16, names = Get32(&head[16]) + 16, records = Get32(&head[32]) + 16;
        if (end > (16u << 20) || names + uint64_t(count) * 4 > end || records + uint64_t(count) * 16 > end)
            return false;
        head.resize(end);
        in.seekg(0);
        if (!in.read(reinterpret_cast<char*>(head.data()), end))
            return false;
        head.push_back(0);
        for (uint32_t i = 0; i < count; i++)
        {
            const uint32_t at = Get32(&head[names + i * 4]) + 16;
            if (at >= end || std::strcmp(reinterpret_cast<const char*>(&head[at]), name))
                continue;
            const uint8_t* record = &head[records + i * 16];
            const uint32_t packed = Get32(record + 12);
            if (packed > (64u << 20))
                return false;
            std::vector<uint8_t> z(packed);
            in.seekg(Get32(record));
            in.read(reinterpret_cast<char*>(z.data()), packed);
            return blades::renderer::Inflate(z.data(), size_t(in.gcount()), out, size);
        }
        return false;
    }

    // Zero and Michelle need a start with them chosen (SceneModels).
    int Costume()
    {
        const int pick = options::Costume();
        return pick >= 5 && !s_others ? 0 : pick;
    }

    std::filesystem::path Opened(const std::filesystem::path& host, const std::filesystem::path& cache)
    {
        namespace fs = std::filesystem;
        static const bool s_off = std::getenv("BLADES_NO_DATA_PATCH") != nullptr;
        if (host.filename() != "xb2.vromfs.bin")
            return host;
        s_gameDir = host.parent_path();
        s_others = options::Costume() >= 5;
        std::ifstream in(host, std::ios::binary);
        std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (s_off || file.size() < 32 || std::memcmp(file.data(), "VRFSX360", 8))
            return host;
        std::vector<uint8_t> raw;
        if (!blades::renderer::Inflate(&file[16], file.size() - 16, raw, Get32(&file[8])) || raw.size() < 16 || !Patch(raw))
        {
            Log("Data: %s is used as it is", host.string().c_str());
            return host;
        }
        const std::vector<uint8_t> packed = Store(raw);
        uint8_t head[16];
        std::memcpy(head, "VRFSX360", 8);
        Put32(head + 8, uint32_t(raw.size()));
        Put32(head + 12, uint32_t(packed.size()));
        std::error_code ec;
        fs::create_directories(cache, ec);
        const fs::path out = cache / "xb2.vromfs.bin", part = cache / "xb2.vromfs.part";
        {
            std::ofstream f(part, std::ios::binary | std::ios::trunc);
            f.write(reinterpret_cast<const char*>(head), 16);
            f.write(reinterpret_cast<const char*>(packed.data()), std::streamsize(packed.size()));
            if (!f.good())
            {
                Log("Data: could not write %s: the game's own is used", part.string().c_str());
                return host;
            }
        }
        fs::rename(part, out, ec);
        if (ec)
        {
            Log("Data: could not write %s: the game's own is used", out.string().c_str());
            return host;
        }
        return out;
    }
}
#endif
