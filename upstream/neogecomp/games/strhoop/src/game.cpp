// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of neogecomp.
// Street Hoop (1994, Data East; Street Slam in the USA, Dunk Dream in Japan): facts for the arcade sports toolkit
// (runtime/sports.h).
//
// Work RAM notes (found from RAM logs of scripted games, each checked in the game's 68000 code):
//   0x101A4E (u16)  : what the game is doing: 4 team select (0x01F6BE), 5 a half played (0x0016D8), 6 the half over
//                     (0x001752), 8 the next one set up, 9 the continue offered (0x001D3E)
//   0x101A48 (u16)  : the half (1, 2; 0x001962 counts it), 0x101A4A (u16): the match of a one-player game (0x00198C)
//   0x101A52 (u16)  : the clock, BCD minutes and seconds; 0x101A54 (u8) tenths; 0x101A55 (u8) frames left of the tenth
//                     (0x005948 counts them, and the clock with them)
//   0x101A0A, 0x101A0E (u16 BCD) : each side's score (compared at 0x01E7BE)
//   0x101A5A, 0x101A5C (u16)     : each side's SUPER SHOT gauge, full at C000 (the attract show's, 0x0013FE)
//   0x10E072 (u16)  : the court, 8 to 50 in steps of 8 (the five courts, twice), chosen at 0x01FC38 before the half is set up (0x02715E)
//   0x10E2DA, 0x10E2DC (u16)     : each side's team
//   0x100A3E, 3F (u8) : each side's state as the game keeps it (1 a person plays); 0x100A16, 17 as it was the frame
//                     before: a side become 1 since is a player joining, and begins a new game (0x00298C)
//   0x101C6E + 0x200 n : the players, three a side, then the ball (0x10286E)
//     +0x04 (u8) bit 5 = can touch and be touched, +0x0A (u16) frame (bit 15 = turned round), +0x10 (u16) across the
//     court, +0x14 (u16) down the court, +0x18 (u16) height, +0x1C (u16) turned round, +0x44 (u16) not 0 = touches
//     nothing, +0x46 (u16) side (1, 2; 3 the ball), +0x17F (u8) 1 = a person plays its side (0x010DE0, 0x014248)
//   0x101A38, 0x101A3C (u16) : the picture's left and top (0x002B4C)
//   ROM 0x0C8000    : each frame's boxes (0x02E8A2): how many less one (negative: none), then for each its middle
//                     (across, down the court, height), its half sizes, what it does and what is done to it
#include "../../../runtime/native68k.h"
#include "../../../runtime/sports.h"
#include "songs.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace neogecomp {

namespace {
    using sports::Byte;
    using sports::SetByte;
    using sports::SetWord;
    using sports::SWord;
    using sports::Word;

    constexpr uint32_t kState = 0x101A4E, kHalf = 0x101A48, kMatch = 0x101A4A;
    constexpr uint32_t kClock = 0x101A52, kClockFrames = 0x101A55;
    constexpr uint32_t kScore = 0x101A0A, kGauge = 0x101A5A;
    constexpr uint32_t kCourt = 0x10E072, kTeams = 0x10E2DA;
    constexpr uint32_t kSideState = 0x100A3E, kSideBefore = 0x100A16;
    constexpr uint32_t kObjects = 0x101C6E, kObjectSize = 0x200, kPlayers = 6, kBall = 6;
    constexpr uint32_t kBallState = 0x10E21E;
    constexpr uint32_t kCameraX = 0x101A38, kCameraY = 0x101A3C;
    constexpr uint32_t kBiosMode = 0x10FDAF, kBiosPlayers = 0x10FDB6;
    constexpr uint32_t kBoxTable = 0x0C8000;
    constexpr uint16_t kGaugeFull = 0xC000;
    constexpr int kCourts = 5;
    constexpr uint16_t kTeamSelect = 4, kHalfPlayed = 5, kHalfOver = 6;

    // A person's game (the BIOS's mode 2; 1 is the attract show), the BIOS done with its RAM test
    bool InGame(const Board &b) {
        return b.l.cartVectors && b.frame >= 600 && Byte(b, kBiosMode) == 2;
    }

    bool InMatch(const Board &b) {
        const uint16_t state = Word(b, kState);
        return InGame(b) && (state == kHalfPlayed || state == kHalfOver) && Word(b, kHalf) != 0;
    }

    bool Playing(Board &b) {
        return InMatch(b) && Word(b, kState) == kHalfPlayed && (Word(b, kClock) | Word(b, kClock + 2)) != 0;
    }

    // As a half is set up: a new game's first match has the court chosen, both halves
    bool CourtHook(M68K &c) {
        Board &b = static_cast<Board &>(c.bus);
        const int want = sports::TargetStage(b);
        if (want >= 0 && want < kCourts && InGame(b) && Word(b, kMatch) <= 1) {
            SetWord(b, kCourt, static_cast<uint16_t>((want + 1) * 8));
        }
        return false;
    }

    int CurrentCourt(const Board &b) {
        const int court = Word(b, kCourt) / 8 - 1;
        return InMatch(b) && court >= 0 ? court % kCourts : -1;
    }

    // To the team select (the player's own choice; the match after it is on the court chosen)
    int UnseenTo(Board &b, int) {
        if (b.frame >= 3000 || (InGame(b) && Word(b, kState) == kTeamSelect)) {
            return -1;
        }
        if (b.frame < 800) {
            return 0;
        }
        const uint64_t t = (b.frame - 800) % 40;
        if (Byte(b, kBiosPlayers) == 0) {
            return t < 4 ? kUnseenCoin : t >= 16 && t < 20 ? kUnseenStart : 0;
        }
        return t < 4 ? static_cast<int>(kInButton1) : 0; // (past How to play)
    }

    int FromBcd(uint16_t v) {
        return (v >> 12) * 1000 + (v >> 8 & 15) * 100 + (v >> 4 & 15) * 10 + (v & 15);
    }

    void Lives(const Board &b, int out[2]) {
        out[0] = FromBcd(Word(b, kScore));
        out[1] = FromBcd(Word(b, kScore + 4));
    }

    int Round(const Board &b) {
        return InMatch(b) ? Word(b, kHalf) : 0;
    }

    // (the two teams too: the winner of a two-player match goes on against the computer's first team)
    int Match(const Board &b) {
        return InMatch(b) ? (Word(b, kMatch) & 0xFF) << 16 | (Word(b, kTeams) & 0xFF) << 8 | (Word(b, kTeams + 2) & 0xFF) : 0;
    }

    void GivenToPerson(Board &b, int side) {
        if ((side != 0 && side != 1) || !InMatch(b)) {
            return;
        }
        const uint32_t s = static_cast<uint32_t>(side);
        SetByte(b, kBiosPlayers + s, 1);
        SetByte(b, kSideState + s, 1);
        SetByte(b, kSideBefore + s, 1); // (not a player joining)
        for (uint32_t n = 0; n < 3; n++) {
            SetByte(b, kObjects + (s * 3 + n) * kObjectSize + 0x17F, 1);
        }
    }

    void InfiniteTime(Board &b) {
        if (Playing(b)) {
            SetByte(b, kClockFrames, 3);
        }
    }

    void FullGauge(Board &b) {
        if (Playing(b)) {
            SetWord(b, kGauge, kGaugeFull);
            SetWord(b, kGauge + 2, kGaugeFull);
        }
    }

    uint16_t RomWord(const Board &b, uint32_t a) {
        return a + 2 <= b.program.size() ? static_cast<uint16_t>(b.program[a] << 8 | b.program[a + 1]) : 0;
    }
    int RomSWord(const Board &b, uint32_t a) {
        return static_cast<int16_t>(RomWord(b, a));
    }

    // What a box does (the first word of its two; the second is what is done to it): takes the ball, and nothing else
    constexpr uint16_t kHands = 0x0008;

    void ReadBoxes(const Board &b, std::vector<HitBox> &out) {
        if (!InMatch(b)) {
            return;
        }
        const int left = SWord(b, kCameraX), top = SWord(b, kCameraY) + 16;
        for (uint32_t n = 0; n <= kBall; n++) {
            const uint32_t o = kObjects + n * kObjectSize;
            // (0x007856: no ball while it is held for a throw-in)
            if (!(Byte(b, o + 4) & 0x20u) || Word(b, o + 0x44) != 0 || (n == kBall && Word(b, kBallState) == 3)) {
                continue;
            }
            const uint16_t frame = Word(b, o + 0x0A);
            const bool turned = (Word(b, o + 0x1C) != 0) != ((frame & 0x8000u) != 0);
            const uint32_t at = kBoxTable + (frame & 0x7FFFu) * 4u;
            uint32_t box = static_cast<uint32_t>(RomWord(b, at)) << 16 | RomWord(b, at + 2);
            const int count = RomSWord(b, box) + 1;
            box += 2;
            for (int i = 0; i < count && i < 8; i++, box += 16) {
                const int across = RomSWord(b, box);
                // (the picture is seen from the front and above: down the court and height are both down and up it)
                const int x = SWord(b, o + 0x10) + (turned ? -across : across) - left;
                const int y = SWord(b, o + 0x14) + RomSWord(b, box + 2) - SWord(b, o + 0x18) - RomSWord(b, box + 4) - top;
                const int w = RomSWord(b, box + 6), h = RomSWord(b, box + 10);
                if (w <= 0 || h <= 0 || x + w < 0 || x - w >= 320 || y + h < 0 || y - h >= 224) {
                    continue;
                }
                const uint16_t does = RomWord(b, box + 12);
                const HitBox::Kind kind = n == kBall          ? HitBox::Bullet
                                          : does == kHands   ? HitBox::Guard
                                          : n < kPlayers / 2 ? HitBox::Ship
                                                             : HitBox::Body;
                out.push_back({static_cast<float>(x - w), static_cast<float>(y - h), static_cast<float>(x + w),
                               static_cast<float>(y + h), kind, 2});
            }
        }
    }

    // Widescreen: the game scrolls a 64-column panorama (16 pixels a column, 1024 pixels in the buffer at 10C060,
    // copied to VRAM sprites 1..63 as tiles, 1 = column 0). A 4:3 view shows a chain of 21 columns starting at
    // floor((cameraRaw - E00) / 16); the game's cameraRaw runs E20..1090, so the view moves across world pixels
    // 32..976 (the court's 944-pixel panorama, buffer columns 2..60). The picture is 406 x 224: the board's 320 in
    // the middle and 43 pixels more each side. The camera of the wide picture is held inside the panorama
    // (wideCam = clamp(cam, 75, 613), where 75 = 32 + 43 and 613 = 976 - 363); when it is held, the game's own
    // columns (the background chain and the sprite builder's columns) are drawn shifted by cam - wideCam so they
    // stay on the scenery. The chain already draws 21 of the panorama's columns; the few that the wide view sees
    // beyond it (at most six) are added as `columns` from the same VRAM tiles, behind the active sprites.
    constexpr int kMapBase = 0xE00, kSceneFirst = 32, kSceneLast = 976; // (last exclusive, in panorama pixels)
    constexpr int kWideMargin = NeoVideo::kMargin;
    constexpr int kWideCamMin = kSceneFirst + kWideMargin, kWideCamMax = kSceneLast - (NeoVideo::kWideWidth - kWideMargin);

    struct WideCam {
        int cam, wide; // (panorama pixels: raw - E00, and the held camera of the 406-pixel picture)
        int shift() const { return cam - wide; }
    };
    WideCam ReadWideCam(const Board &b) {
        // (the game's own camera can go a little past its usual bounds (E20..1090): its 320-pixel view still stays
        // inside the 64-column panorama, so the board's shift follows the true camera while the wide view is held
        // inside the court's scene [32, 976))
        const int raw = static_cast<int>(Word(b, kCameraX)) - kMapBase;
        const int cam = std::clamp(raw, 0, 64 * 16 - NeoVideo::kWidth);
        return {cam, std::clamp(cam, kWideCamMin, kWideCamMax)};
    }

    bool WideActive(const Board &b) {
        return InMatch(b);
    }

    // (the scene offsets of the columns the wide picture last showed: the game's busy VBlank can overrun a frame
    // and skip the board's upload/relocation, so the previous columns are shown again; WideScenery puts their
    // offsets back on such a frame, so the screen-fixed columns (big score / 3 POINT) stay where they belong)
    thread_local int g_lastOffsets[381] = {};
    thread_local uint64_t g_lastRelocFrame = ~0ull;
    thread_local uint64_t g_lastWideFrame = ~0ull;
    thread_local bool g_offsetsValid = false;

    bool WideScenery(Board &b) {
        // (called for the frame whose wide picture the board allocated before its CPU ran: the game may change its
        // mode during the frame, e.g. from a half played to the half-over screen, and that frame's picture is still
        // the match's one)
        if (!sports::WideOn(b)) {
            g_offsetsValid = false;
            g_lastWideFrame = ~0ull;
            return false;
        }
        auto &video = b.video;
        const bool consecutive = g_lastWideFrame != ~0ull && g_lastWideFrame + 1 == b.frame;
        if (!consecutive) {
            g_offsetsValid = false; // (first wide frame, or after a load / mode change: no columns of the last frame)
        } else if (g_offsetsValid && g_lastRelocFrame != b.frame) {
            // (the board's upload/relocation has not run yet this frame, or not at all: the columns shown are the
            // previous ones, whose offsets must be put back after ClearWide reset them)
            std::copy_n(g_lastOffsets, 381, video.sceneOffset);
        }
        g_lastWideFrame = b.frame;
        const auto &v = video.s.vram;
        // The picture shown this frame is the one the board's sprites and chain were built for in the previous
        // vblank, while the camera work RAM may already have moved on (up to 8 pixels on a fast pass). Take the
        // displayed camera and Y from the background chain itself: its start column is a non-sticky 27-row sprite
        // n in 1..63 whose SCB4 X is the smooth offset -(frac).
        int chainStart = -1, chainHeight = 0, camDisplayed = 0, top = 0;
        for (int n = 1; n < 64; n++) {
            const uint16_t scb3 = v[0x8200 + n];
            if ((scb3 & 0x40) || scb3 == 0) {
                continue;
            }
            const int xr = v[0x8400 + n] >> 7;
            const int xs = xr >= 256 ? xr - 512 : xr;
            if (xs <= 0 && xs > -16) {
                chainStart = n;
                chainHeight = scb3 & 0x3F;
                camDisplayed = (n - 1) * 16 - xs;
                top = (0x200 - (scb3 >> 7)) & 0x1FF;
                break;
            }
        }
        // During the game's white flash the chain's start height is cleared (the start slot stays marked, with
        // SCB3's Y bits held): no scenery is shown at all (empty pixels are the board's white backdrop), so the
        // wide margins are left empty too instead of keeping the panorama columns.
        const bool scenery = chainStart >= 0 && chainHeight == 27;
        const int rawCam = chainStart >= 0 ? camDisplayed : static_cast<int>(Word(b, kCameraX)) - kMapBase;
        const int cam = std::clamp(rawCam, 0, 64 * 16 - NeoVideo::kWidth);
        const int wideCam = std::clamp(cam, kWideCamMin, kWideCamMax);
        const int shift = cam - wideCam;
        video.sceneShift = shift;
        video.viewLeft = -kWideMargin;
        if (scenery) {
            // (columns the 400-pixel view shows: panorama x in [wideCam - 43, wideCam + 363), all inside cols 2..60)
            const int first = std::max(2, (wideCam - kWideMargin) >> 4);
            const int last = std::min(61, (wideCam + (NeoVideo::kWideWidth - kWideMargin) + 15) >> 4);
            // (the chain the game shows has 21 columns from its start column floor(uint(cam) / 16))
            const int chainFirst = cam >> 4, chainLast = chainFirst + 20;
            for (int k = first; k < last; k++) {
                if (k >= chainFirst && k <= chainLast) {
                    continue; // (the game's own chain draws it, shifted by sceneShift)
                }
                if (k + 1 > 63) {
                    continue;
                }
                auto &col = video.columns.emplace_back();
                col.sprite = 0; // (behind every active sprite: drawn first by the scenery pass)
                col.x = k * 16 - wideCam;
                col.y = top;
                col.rows = 27;
                std::copy_n(&v[(k + 1) * 64], 64, col.words);
            }
        }
        // HUD: the fix layer's own tiles, moved as they are shown (sizes unchanged). The game's HUD occupies fixed
        // 8-tile columns in the fix map: top rows 2..3 (screen y 0..15) have the left team name at columns 2..15,
        // the score at 17..22 and the right name at 24..37; rows 24..28 (y 176..215) hold the left gauge/fire block
        // at columns 1..14, the timer at 17..22 and the right gauge/fire block at 25..38; row 29 (y 216..223) holds
        // the LEVEL-4 / CREDIT line. (The animated SUPER SHOT flames are fix tiles in the same gauge blocks, so the
        // whole blocks are moved to the corners; the timer and top score are already centred and stay put.)
        // The court-entry dissolve is a full-screen fix mask: border tiles 47F/7FF (solid black) and animated mask
        // tiles 788..78F. Extend that mask to the wide margins as well, so the whole 16:9 picture fades in together
        // (and no white backdrop flashes on the margins during a frame with no scenery yet).
        int maskTiles = 0, otherTiles = 0;
        for (int c = 0; c < 40; c++) {
            for (int r = 0; r < 32; r++) {
                const uint16_t code = v[0x7000 + c * 32 + r] & 0xFFF;
                if (code == 0xFFF || code == 0x0FF) {
                    continue;
                }
                if (code == 0x47F || code == 0x7FF || (code >= 0x780 && code <= 0x78F)) {
                    maskTiles++;
                } else {
                    otherTiles++;
                }
            }
        }
        video.wideFixFull = otherTiles == 0 && maskTiles > 500;

        constexpr int kScreen = NeoVideo::kWideWidth, kEdge = 8;
        video.wideFix.push_back({16, 0, 112, 16, kEdge});                              // top left team name
        video.wideFix.push_back({136, 0, 48, 16, (kScreen - 48) / 2});                 // top score
        video.wideFix.push_back({192, 0, 112, 16, kScreen - kEdge - 112});             // top right team name
        video.wideFix.push_back({8, 176, 112, 40, kEdge});                             // left SUPER SHOT gauge + flames
        video.wideFix.push_back({136, 184, 48, 32, (kScreen - 48) / 2});               // timer
        video.wideFix.push_back({200, 176, 112, 40, kScreen - kEdge - 112});           // right SUPER SHOT gauge + flames
        video.wideFix.push_back({128, 216, 168, 8, (kScreen - 168) / 2});              // LEVEL-4 / CREDIT line
        return true;
    }

    // The sprite builder (0x2C90 and 0x2D7C) drops a 16-pixel column outside its 304-pixel active window (-8..311)
    // at 0x2CE8 / 0x2DD4. In widescreen a column in the wide scene is wanted too, but the game's sprite arrays are
    // left exactly as the board has them (their tile-fill stream remembers the previous frame, and their upload
    // clock is the game's own). An extra column is therefore built into a private scratch page (360000, see
    // NeoGeo::wideScratch) with the builder's own code: its pointers are moved there for that column, the visible
    // path runs, and at the loop's back-edge the real pointers, the column count and the cycles the culled path
    // would have taken (44) are put back. After the board's normal VRAM upload, the extra columns are inserted
    // into the sprite tables in their original order (0x2F5C). Physics, rules, RAM and timing stay the board's.
    constexpr int kMaxExtraColumns = 24;
    constexpr int kMaxBuiltColumns = 256;
    constexpr uint32_t kScratchBase = 0x360000u, kScratchSlot = 0x100u;
    constexpr int kScratchScb1 = 0x00, kScratchScb2 = 0xF0, kScratchScb3 = 0xF2, kScratchScb4 = 0xF4, kScratchPairs = 0xF8;
    constexpr int kSpriteFirst = 129, kSpriteLast = 380;

    bool WideColumn(const Board &b, int16_t x) {
        // (x is the column's board screen X, relative to the game's cameraRaw; in the 406-pixel picture it is drawn
        // at x + shift, and the picture shows scene pixels -43..362)
        const int shift = ReadWideCam(b).shift();
        const int sx = static_cast<int>(x) + shift;
        return sx >= -kWideMargin - 16 && sx < (NeoVideo::kWideWidth - kWideMargin);
    }

    struct ExtraSlot {
        int virt; // place in the full column order the builder would have made
    };
    thread_local ExtraSlot g_extraSlot[kMaxExtraColumns];
    // (builder-order columns drawn in screen coordinates, the game's flag bit 3: clears d3 before placing them, e.g.
    // the big score shown after a basket; kept centred in the wide picture instead of following its scroll shift)
    thread_local uint8_t g_colFixed[kMaxBuiltColumns] = {};
    thread_local int g_frameShift = 0;
    thread_local int g_frameExtras = 0;
    thread_local int g_lastUploadedExtras = 0;
    thread_local uint32_t g_cullX = 0;
    thread_local uint32_t g_checkCycles = 0;
    thread_local uint32_t g_savedA[5] = {};
    thread_local uint32_t g_restoreCycles = 0;
    thread_local uint64_t g_savedBudget = 0;
    thread_local bool g_cullStashed = false;
    thread_local bool g_extra = false;

    bool WideBuilderStart(M68K &c) {
        g_frameExtras = 0;
        g_cullStashed = g_extra = false;
        std::memset(g_colFixed, 0, sizeof g_colFixed);
        const auto &b = static_cast<const Board &>(c.bus);
        g_frameShift = InMatch(b) ? ReadWideCam(b).shift() : 0;
        return false;
    }

    bool WideCull(M68K &c) {
        auto &b = static_cast<Board &>(c.bus);
        if (!sports::WideOn(b)) {
            g_cullStashed = g_extra = false;
            return false;
        }
        g_cullX = c.d[0];
        g_checkCycles = c.cycles;
        g_restoreCycles = 0;
        g_cullStashed = true;
        const uint16_t xu = static_cast<uint16_t>(c.d[0]);
        const bool orig = xu < 0x138 || xu >= 0xFFF8; // (the board's own visible test)
        const bool screenFixed = static_cast<uint16_t>(c.d[3]) == 0; // (the game cleared d3: screen coordinates)
        if (orig) {
            const int virt = static_cast<int>(static_cast<int16_t>(Word(b, 0x109B5C))) + 1 + g_frameExtras;
            if (screenFixed && virt >= 0 && virt < kMaxBuiltColumns) {
                g_colFixed[virt] = 1;
            }
        }
        if (screenFixed) {
            g_cullStashed = false;
            return false; // (left at its board place, which the wide picture keeps centred; never needs a margin copy)
        }
        const bool wide = WideColumn(b, static_cast<int16_t>(c.d[0])) && (orig || g_frameExtras < kMaxExtraColumns);
        g_extra = wide && !orig;
        if (g_extra) {
            const int e = g_frameExtras++;
            const int realBefore = static_cast<int>(static_cast<int16_t>(Word(b, 0x109B5C))) + 1;
            g_extraSlot[e].virt = realBefore + e;
            for (int k = 0; k < 5; k++) {
                g_savedA[k] = c.a[k + 1];
            }
            // (keep the visible column from stopping at the line's time budget before the back-edge hook can put
            // the culled path's cycles back; restored at the back-edge)
            g_savedBudget = c.budget;
            c.budget = std::max<uint64_t>(c.budget, c.cycles + 4096);
            const uint32_t base = kScratchBase + static_cast<uint32_t>(e) * kScratchSlot;
            std::memset(b.wideScratch + e * kScratchSlot, 0, kScratchSlot);
            c.a[1] = base + kScratchScb1; // SCB1 tile words
            c.a[2] = base + kScratchScb2; // SCB2 zoom
            c.a[3] = base + kScratchScb4; // SCB4 X
            c.a[4] = base + kScratchScb3; // SCB3 Y and height
            c.a[5] = base + kScratchPairs;
        }
        if (wide) {
            // (a column at X -8..-1 took the board's second visible test (cmpi #$FFF8 + bcc, 34 cycles);
            // forcing d0 to 0 takes the first (cmpi #$138 + bcs, 18 cycles): give back the 16 cycles at 2CFE)
            g_restoreCycles = orig && xu >= 0xFFF8 ? 16 : 0;
            c.d[0] = 0; // (passes the original compare and branches to the visible path)
        }
        return false;
    }

    bool WideRestoreX(M68K &c) {
        if (sports::WideOn(static_cast<const Board &>(c.bus)) && g_cullStashed) {
            c.d[0] = g_cullX;
            c.cycles += g_restoreCycles;
            g_restoreCycles = 0;
            g_cullStashed = false;
        }
        return false;
    }

    bool WideBackEdge(M68K &c) {
        if (g_extra) {
            auto &b = static_cast<Board &>(c.bus);
            // (the visible path counted this column in the board's RAM: take it back out, and restore the builder's
            // pointers to the board's arrays)
            SetWord(b, 0x109B5C, static_cast<uint16_t>(Word(b, 0x109B5C) - 1));
            for (int k = 0; k < 5; k++) {
                c.a[k + 1] = g_savedA[k];
            }
            const uint32_t spent = static_cast<uint32_t>(c.cycles - g_checkCycles);
            if (spent > 44) {
                c.cycles -= spent - 44;
            }
            c.budget = g_savedBudget;
            g_extra = false;
            g_cullStashed = false;
        }
        return false;
    }

    void RememberOffsets(Board &b) {
        std::copy_n(b.video.sceneOffset, 381, g_lastOffsets);
        g_lastRelocFrame = b.frame;
        g_offsetsValid = true;
    }

    // After the board's own upload: put the original columns and the extra ones together in builder order, in the
    // dynamic sprite slots 129 up, then clear the heights of the slots left unused.
    bool WideRelocateSprites(M68K &c) {
        auto &b = static_cast<Board &>(c.bus);
        auto &v = b.video.s.vram;
        const int countNow = static_cast<int16_t>(Word(b, 0x109B5C));
        const int originalCount = countNow >= 0 ? countNow + 1 : 0;
        if (!sports::WideOn(b)) {
            g_offsetsValid = false;
            // (leaving the wide picture: clear the extra slots of the last wide frame, the game has just uploaded
            // its own columns into 129..129+originalCount-1 again)
            if (g_lastUploadedExtras != 0) {
                for (int n = kSpriteFirst + originalCount; n <= kSpriteLast; n++) {
                    v[0x8200 + n] = 0;
                }
                g_lastUploadedExtras = 0;
            }
            return false;
        }
        const int extras = g_frameExtras;
        if (originalCount + extras == 0 && g_lastUploadedExtras == 0) {
            RememberOffsets(b);
            return false;
        }
        struct Entry {
            uint16_t scb2, scb3, scb4;
            uint16_t words[64];
        };
        thread_local std::vector<Entry> combined;
        const int originals = originalCount;
        const int total = originals + extras;
        if (total > kSpriteLast - kSpriteFirst + 1) {
            g_lastUploadedExtras = 0;
            g_offsetsValid = false;
            return false; // (never with the 24-column reserve)
        }
        combined.resize(static_cast<size_t>(total));
        auto &video = b.video;
        // (the board's upload left the original columns in slots 129..129+originals-1)
        int origAt = 0, extraAt = 0;
        for (int p = 0; p < total; p++) {
            Entry &dst = combined[static_cast<size_t>(p)];
            if (extraAt < extras && g_extraSlot[extraAt].virt == p) {
                const uint8_t *sc = b.wideScratch + extraAt * kScratchSlot;
                auto word = [&](int at) { return static_cast<uint16_t>(sc[at] << 8 | sc[at + 1]); };
                dst.scb2 = word(kScratchScb2);
                dst.scb3 = word(kScratchScb3);
                dst.scb4 = word(kScratchScb4);
                for (int k = 0; k < 64; k += 2) {
                    dst.words[k] = 0x00FF;
                    dst.words[k + 1] = 0x1000;
                }
                const int rows = std::min<int>(dst.scb3 & 0x3F, 32);
                for (int k = 0; k < rows * 2; k++) {
                    dst.words[k] = word(kScratchScb1 + k * 2);
                }
                extraAt++;
            } else {
                const int src = kSpriteFirst + origAt++;
                dst.scb2 = v[0x8000 + src];
                dst.scb3 = v[0x8200 + src];
                dst.scb4 = v[0x8400 + src];
                // The game's tile upload only rewrites the real tile rows and (when the row count shrank since last
                // frame) some empty-tile padding; the rest of the 64-word block keeps whatever was in that slot
                // before. In the board's own numbering the slot kept the same column, but the extra columns shift
                // the slots, so trailing rows must be blanked here or the next animation frame draws stale tiles
                // (green/white stripes under the big score and 3 POINT banner, flames around the gauges).
                for (int k = 0; k < 64; k += 2) {
                    dst.words[k] = 0x00FF;
                    dst.words[k + 1] = 0x1000;
                }
                const uint16_t *srcWords = &v[static_cast<size_t>(src) * 64];
                const int rows = std::min<int>(dst.scb3 & 0x3F, 32);
                std::copy_n(srcWords, rows * 2, dst.words);
            }
        }
        for (int p = 0; p < total; p++) {
            const int dst = kSpriteFirst + p;
            const Entry &e = combined[static_cast<size_t>(p)];
            v[0x8000 + dst] = e.scb2;
            v[0x8200 + dst] = e.scb3;
            v[0x8400 + dst] = e.scb4;
            std::copy_n(e.words, 64, &v[static_cast<size_t>(dst) * 64]);
            video.sceneOffset[dst] = p < kMaxBuiltColumns && g_colFixed[p] ? -g_frameShift : 0;
        }
        for (int n = kSpriteFirst + total; n <= kSpriteLast; n++) {
            v[0x8200 + n] = 0;
        }
        RememberOffsets(b);
        g_lastUploadedExtras = extras;
        return false;
    }

    bool WideUploadEmpty(M68K &c) {
        if (g_lastUploadedExtras != 0) {
            auto &v = static_cast<Board &>(c.bus).video.s.vram;
            for (int n = kSpriteFirst; n <= kSpriteLast; n++) {
                v[0x8200 + n] = 0;
            }
            g_lastUploadedExtras = 0;
        }
        return false;
    }

    sports::Facts Facts() {
        sports::Facts f;
        f.wide = WideScenery;
        f.wideActive = WideActive;
        f.stages = {"Beach", "Park", "Back alley", "Hall", "Arena"};
        f.stageLabel = "Start at court";
        f.start = [](Board &) {
            static bool added = false;
            if (!added) {
                added = true;
                AddHook(0x02715E, "half set up", CourtHook);
                AddHook(0x002B1C, "wide builder start", WideBuilderStart);
                AddHook(0x002CE8, "wide columns", WideCull);
                AddHook(0x002CFE, "wide columns restored", WideRestoreX);
                AddHook(0x002DD4, "wide sprites", WideCull);
                AddHook(0x002DEA, "wide sprites restored", WideRestoreX);
                AddHook(0x002D76, "wide column time", WideBackEdge);
                AddHook(0x002E76, "wide sprite time", WideBackEdge);
                AddHook(0x002F5C, "wide sprite relocation", WideRelocateSprites);
                AddHook(0x002EAE, "wide sprite cleanup", WideUploadEmpty);
            }
        };
        f.stage = CurrentCourt;
        f.playing = Playing;
        f.unseenTo = UnseenTo;
        f.lives = Lives;
        f.round = Round;
        f.match = Match;
        f.givenToPerson = GivenToPerson;
        f.infiniteTime = InfiniteTime;
        f.aids = {{"full_gauge", "Super shot always ready",
                   "Keeps both teams' SUPER SHOT gauges full, to practise the super shots and stopping them.", FullGauge}};
        f.boxes = ReadBoxes;
        f.boxKinds = 1u << HitBox::Ship | 1u << HitBox::Body | 1u << HitBox::Bullet | 1u << HitBox::Guard;
        f.boxNames = {
            {HitBox::Ship, "Left team", "The bodies of the team on the left of the score: what the ball and the other team touch."},
            {HitBox::Body, "Right team", "The bodies of the team on the right of the score: what the ball and the other team touch."},
            {HitBox::Bullet, "Ball", "The ball, as a player's body and hands touch it."},
            {HitBox::Guard, "Hands", "Where a player catches the ball, or picks it up."},
        };
        return f;
    }
} // namespace

const Game &ThisGame() {
    static const Game game = [] {
        Game g = sports::MakeGame(Facts());
        // Data East's driver, as Windjammers has it: the music's table at M1 7100 (read at 0x186F)
        g.soundtrack = {Soundtrack::Driver::DataEast, 0x7100, 0, 0, 0, 0x15, 0};
        g.songs = GameSongs();
        return g;
    }();
    return game;
}

} // namespace neogecomp
