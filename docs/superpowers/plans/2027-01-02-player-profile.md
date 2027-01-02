# Player Profile Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Steps use checkbox syntax.

**Goal:** the original profile screens open offline and change name, portrait and frame, saved locally.

**Architecture:** pure rules in `player_profile.h` (host tested); `player_profile_runtime.h` answers the four server calls and sets the session; generated `player_portraits.h` + `portrait_icons.png` join the tables and atlas switch of `extra_heroes_runtime.h`.

**Tech Stack:** C++17 bridge (NDK), IL2CPP API, Python/Pillow/UnityPy.

**Spec:** [PLAYER_PROFILE](../../development/PLAYER_PROFILE.md)

## Global Constraints

- RVAs of 1.9.1 only, every hook checks its 16-byte prologue; no managed offsets; Unity thread only.
- Portraits 100–103, 151, 401–410. Frames 200–203, 251, 311, 312; never 301/302.
- Name: 3 to 12 text elements (the screen counts), free, unlimited.
- Saves are only changed by the player's own action. No push.

## Review Focus

- Save with an unknown `Icon` or `IconFrame` → default, never an exception (`GetPortraitCfgByIconId` throws).
- Name with quotes, backslash, emoji → valid JSON after writing (Task 1).
- Hero tables failed to join → portraits 401+ fall back to 100 (Task 1).
- Closing the name screen without changing → must work (the original "first time" mode blocks it) (Task 3).
- Robin/Mage icons after a portrait was shown in a reused sprite (Task 4, `test_heroes.py`).

### Task 1: Rules — `offline/native/player_profile.h`, `tests/player_profile_test.cpp`

**Produces** (`namespace kinja`): `bool portrait_exists(int64_t, bool ours)`, `bool frame_exists(int64_t)`, `int32_t portrait_or_default(int64_t, bool ours)` (100), `int32_t frame_or_default(int64_t)` (312, the frame the Home already draws), `bool valid_player_name(const std::string&)`, `std::string player_icons_json(int32_t portrait, int32_t frame, bool ours)`.

- [x] Failing test: IDs in and out, defaults for 0/-1/999/301, names of 0, 2, 3 and 12 characters, emoji, control character, `#nick`; JSON holds 15 portraits + 7 frames.
- [x] Implement, run on the host runner, commit.

### Task 2: Art and rows — `tools/assets/make_portraits.py`

**Produces:** `offline/assets/ui/portrait_icons.png` (512×512) and `offline/native/player_portraits.h` with `kPortraitRows` (10 `PlayerPortraitCfg`, 5 `Language`) and `kPortraitIcons` (`perfil_401`…`perfil_410`).

- [x] Write, look at the sheet, add the rows to `inject` and the sheet to the atlas switch, commit.

### Task 3: Runtime — `offline/native/player_profile_runtime.h`

- [x] Function 209 in `set_local_opening_functions`.
- [x] `begin_session`: `InitPlayerPortraitData`, `CurHeadId`, `CurHeadFrameId`, `RenameCount` ≥ 1 in memory.
- [x] Hooks: `GetPlayerHeadData`, `ReqChangePlayerHead`, `ReqDischargePlayerHeadFrame`, `SetName`, `UIRoleName.UpdatePage` (cost 0, free button), `UIPersonalPanel.DoAwake` (badges off).
- [x] Build the QA library, commit.

### Task 4: In the game (test copy, BlueStacks)

- [x] Open the profile, change name, portrait and frame, see the top bar, restart, close without changing.
- [x] `tools/qa/test_heroes.py` still passes. Guide, report and NEXT_STEPS updated, commit.
