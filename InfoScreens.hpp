#ifndef INFO_SCREENS_HPP
#define INFO_SCREENS_HPP

#include "Renderer.hpp"
#include "Backgrounds.hpp"
#include "Audio.hpp"
#include "ScoreSystem.hpp"
#include "SaveManager.hpp"

class LeaderboardScreen {
private:
    Renderer rd;
    LevelBackground bg;
    bool bgTried = false;

    static void appendStr(char* dst, int maxLen, const char* src) {
        int len = 0;
        while (len < maxLen - 1 && dst[len] != '\0') {
            len++;
        }
        int i = 0;
        while (src[i] != '\0' && len < maxLen - 1) {
            dst[len++] = src[i++];
        }
        dst[len] = '\0';
    }

    static void appendInt(char* dst, int maxLen, int val) {
        char numBuf[16];
        int n = 0;
        if (val == 0) {
            numBuf[n++] = '0';
        }
        else {
            bool neg = false;
            int v = val;
            if (v < 0) {
                neg = true;
                v = -v;
            }
            char rev[16];
            int r = 0;
            while (v > 0) {
                rev[r++] = static_cast<char>('0' + (v % 10));
                v /= 10;
            }
            if (neg) numBuf[n++] = '-';
            while (r > 0) {
                numBuf[n++] = rev[--r];
            }
        }
        numBuf[n] = '\0';
        appendStr(dst, maxLen, numBuf);
    }

    static void appendPaddedRank(char* dst, int maxLen, int rank) {
        if (rank >= 0 && rank < 10) {
            appendStr(dst, maxLen, " ");
        }
        appendInt(dst, maxLen, rank);
    }

public:
    void draw(sf::RenderWindow& w, const Leaderboard& lb, const Progress& prog) {
        w.clear(PAL_BG);
        if (!bgTried) { bg.load(WIN_W, WIN_H); bgTried = true; }
        bg.draw(w, WIN_W, WIN_H);
        rd.text(w, "LEADERBOARD - ENDLESS SURVIVAL", 34, WIN_W / 2.0f, 70, PAL_TITLE, true);

        char b[80];
        for (int i = 0; i < 10; i++) {
            b[0] = '\0';
            appendPaddedRank(b, 80, i + 1);
            if (i < lb.getCount()) {
                appendStr(b, 80, ".   ");
                appendInt(b, 80, lb.get(i));
                appendStr(b, 80, " seconds");
            }
            else {
                appendStr(b, 80, ".   ---");
            }
            rd.text(w, b, 22, WIN_W / 2.0f, 140 + i * 38.0f, i < lb.getCount() ? PAL_TEXT : PAL_GREY, true);
        }

        b[0] = '\0';
        appendStr(b, 80, "Best this save: ");
        appendInt(b, 80, prog.endlessBest);
        appendStr(b, 80, " s    Campaign stars: ");
        appendInt(b, 80, prog.totalStars());
        appendStr(b, 80, "/60");

        rd.text(w, b, 16, WIN_W / 2.0f, 560, PAL_DIM, true);
        if (prog.dailyDate > 0) {
            char d[100];
            int month = (prog.dailyDate / 100) % 100;
            int day = prog.dailyDate % 100;
            d[0] = '\0';
            appendStr(d, 100, "Last Daily Challenge (");
            appendInt(d, 100, prog.dailyDate / 10000);
            appendStr(d, 100, month < 10 ? "-0" : "-");
            appendInt(d, 100, month);
            appendStr(d, 100, day < 10 ? "-0" : "-");
            appendInt(d, 100, day);
            appendStr(d, 100, "): best ");
            appendInt(d, 100, prog.dailyBest);
            appendStr(d, 100, " s");
            rd.text(w, d, 16, WIN_W / 2.0f, 595, PAL_DIM, true);
        }
        rd.text(w, "[ESC] back", 16, WIN_W / 2.0f, 680, PAL_DIM, true);
    }
};

class SettingsScreen {
private:
    Renderer rd;
    LevelBackground bg;
    bool bgTried = false;
    sf::Clock clock;
    int row = 0;

    static void appendStr(char* dst, int maxLen, const char* src) {
        int len = 0;
        while (len < maxLen - 1 && dst[len] != '\0') {
            len++;
        }
        int i = 0;
        while (src[i] != '\0' && len < maxLen - 1) {
            dst[len++] = src[i++];
        }
        dst[len] = '\0';
    }

    static void appendInt(char* dst, int maxLen, int val) {
        char numBuf[16];
        int n = 0;
        if (val == 0) {
            numBuf[n++] = '0';
        }
        else {
            bool neg = false;
            int v = val;
            if (v < 0) {
                neg = true;
                v = -v;
            }
            char rev[16];
            int r = 0;
            while (v > 0) {
                rev[r++] = static_cast<char>('0' + (v % 10));
                v /= 10;
            }
            if (neg) numBuf[n++] = '-';
            while (r > 0) {
                numBuf[n++] = rev[--r];
            }
        }
        numBuf[n] = '\0';
        appendStr(dst, maxLen, numBuf);
    }

    static void appendSpeed2Decimals(char* dst, int maxLen, int speed100) {
        if (speed100 < 0) {
            appendStr(dst, maxLen, "-");
            speed100 = -speed100;
        }
        int whole = speed100 / 100;
        int frac = speed100 % 100;

        char wholeBuf[16];
        int wIdx = 0;
        if (whole == 0) {
            wholeBuf[wIdx++] = '0';
        }
        else {
            char rev[16];
            int r = 0;
            while (whole > 0) {
                rev[r++] = static_cast<char>('0' + (whole % 10));
                whole /= 10;
            }
            while (r > 0) {
                wholeBuf[wIdx++] = rev[--r];
            }
        }
        wholeBuf[wIdx] = '\0';

        char fracBuf[4];
        fracBuf[0] = static_cast<char>('0' + (frac / 10));
        fracBuf[1] = static_cast<char>('0' + (frac % 10));
        fracBuf[2] = '\0';

        appendStr(dst, maxLen, wholeBuf);
        appendStr(dst, maxLen, ".");
        appendStr(dst, maxLen, fracBuf);
    }

public:
    // returns true when the screen should close
    // Rows: 0 music volume, 1 sound-effect volume, 2 animation speed, 3 animations on/off
    bool handleKey(sf::Keyboard::Key key, Progress& prog) {
        using K = sf::Keyboard::Key;
        if (key == K::Escape) return true;
        if (key == K::Up || key == K::W) { row = (row + 3) % 4; playSfx(SFX_CLICK); }
        if (key == K::Down || key == K::S) { row = (row + 1) % 4; playSfx(SFX_CLICK); }
        int dir = 0;
        if (key == K::Left || key == K::A) dir = -1;
        if (key == K::Right || key == K::D) dir = 1;
        if (dir != 0) {
            if (row == 0) { prog.musicVol += dir; if (prog.musicVol < 0) prog.musicVol = 0; if (prog.musicVol > 10) prog.musicVol = 10; }
            else if (row == 1) { prog.sfxVol += dir; if (prog.sfxVol < 0) prog.sfxVol = 0; if (prog.sfxVol > 10) prog.sfxVol = 10; }
            else if (row == 2) { prog.animSpeed100 += dir * 25; if (prog.animSpeed100 < 25) prog.animSpeed100 = 25; if (prog.animSpeed100 > 400) prog.animSpeed100 = 400; }
            else prog.animEnabled = prog.animEnabled ? 0 : 1;
            if (g_audio) g_audio->setVolumes(prog.musicVol, prog.sfxVol);
            playSfx(SFX_CLICK);
        }
        if (key == K::T || key == K::Space || key == K::Enter) { prog.animEnabled = prog.animEnabled ? 0 : 1; playSfx(SFX_CLICK); }
        if (key == K::Delete) {
            prog.reset();
            if (g_audio) g_audio->setVolumes(prog.musicVol, prog.sfxVol);
        }
        return false;
    }

    void draw(sf::RenderWindow& w, const Progress& prog) {
        w.clear(PAL_BG);
        if (!bgTried) { bg.load(WIN_W, WIN_H); bgTried = true; }
        bg.draw(w, WIN_W, WIN_H);
        rd.text(w, "SETTINGS", 38, WIN_W / 2.0f, 60, PAL_TITLE, true);

        char b[100];
        const float rowY[4] = { 115.0f, 185.0f, 255.0f, 325.0f };
        for (int r = 0; r < 4; r++) {
            bool sel = (r == row);
            sf::Color tc2 = sel ? PAL_TEXT : PAL_DIM;
            if (r == 0) {
                b[0] = '\0';
                appendStr(b, 100, "Music volume:  ");
                appendInt(b, 100, prog.musicVol);
                appendStr(b, 100, " / 10");
            }
            else if (r == 1) {
                b[0] = '\0';
                appendStr(b, 100, "Sound effects volume:  ");
                appendInt(b, 100, prog.sfxVol);
                appendStr(b, 100, " / 10");
            }
            else if (r == 2) {
                b[0] = '\0';
                appendStr(b, 100, "Animation speed:  x");
                appendSpeed2Decimals(b, 100, prog.animSpeed100);
            }
            else {
                b[0] = '\0';
                appendStr(b, 100, "Animations:  [ ");
                appendStr(b, 100, prog.animEnabled ? "ON" : "OFF");
                appendStr(b, 100, " ]");
            }
            rd.text(w, b, 22, WIN_W / 2.0f, rowY[r], tc2, true);
            if (sel) rd.text(w, ">", 22, WIN_W / 2.0f - 270.0f, rowY[r], PAL_TEXT, true);
            if (r < 3) {
                float frac = r == 0 ? prog.musicVol / 10.0f : (r == 1 ? prog.sfxVol / 10.0f : (prog.animSpeed100 - 25) / 375.0f);
                rd.rect(w, 460, rowY[r] + 20, 400, 12, sf::Color(20, 12, 30), sel ? PAL_TEXT : PAL_PANEL_EDGE, 2.0f);
                rd.rect(w, 460, rowY[r] + 20, 400.0f * frac, 12, PAL_BLUE, PAL_BLUE, 0.0f);
            }
        }
        bool on = prog.animEnabled != 0;

        // ---- live preview: a traversal that runs at the chosen speed ----
        float spd = prog.animSpeed100 / 100.0f;
        float t = clock.getElapsedTime().asSeconds();
        const int N = 5;
        float step = 0.40f / spd;                       // same step time the game uses
        int active = on ? (int)(t / step) % (N + 3) : N;
        rd.rect(w, 340, 385, 640, 140, sf::Color(20, 12, 30, 200), PAL_PANEL_EDGE, 2.0f);
        rd.text(w, "PREVIEW", 14, WIN_W / 2.0f, 400, PAL_DIM, true);
        float px[N];
        for (int i = 0; i < N; i++) px[i] = 400.0f + i * 130.0f;
        for (int i = 0; i + 1 < N; i++) rd.line(w, px[i], 455, px[i + 1], 455, sf::Color(160, 120, 200), 2.5f);
        for (int i = 0; i < N; i++) {
            sf::Color fill = i < active ? sf::Color(40, 110, 70) : sf::Color(60, 40, 90);
            if (on && i == active) fill = sf::Color(60, 110, 200);
            sf::CircleShape c(22.0f);
            c.setOrigin({ 22.0f, 22.0f });
            c.setPosition({ px[i], 455.0f });
            c.setFillColor(fill);
            c.setOutlineThickness(3.0f);
            c.setOutlineColor(i < active ? PAL_GREEN : (on && i == active ? PAL_BLUE : PAL_PANEL_EDGE));
            w.draw(c);
            char nb[4]; nb[0] = (char)('1' + i); nb[1] = '\0';
            rd.text(w, nb, 17, px[i], 454, PAL_TEXT, true);
        }
        char cap[100];
        cap[0] = '\0';
        if (on) {
            appendStr(cap, 100, "Each step takes ");
            appendSpeed2Decimals(cap, 100, (4000 + prog.animSpeed100 / 2) / prog.animSpeed100);   // seconds, 2 decimals
            appendStr(cap, 100, " s");
        }
        else appendStr(cap, 100, "Animations OFF: every step appears instantly");
        rd.text(w, cap, 14, WIN_W / 2.0f, 505, PAL_DIM, true);

        rd.text(w, "[Up/Down] choose a setting   [Left/Right] change it   [T] animations on/off", 15, WIN_W / 2.0f, 560, PAL_DIM, true);
        rd.text(w, "[F9] mute / unmute all sound (works on every screen)", 15, WIN_W / 2.0f, 590, PAL_DIM, true);
        rd.text(w, "Speed and animations apply to campaign levels, Sandbox and Endless Survival.", 15, WIN_W / 2.0f, 620, PAL_DIM, true);
        rd.text(w, "[Delete] reset ALL progress   [ESC] back (saves)", 16, WIN_W / 2.0f, 665, PAL_DIM, true);
    }
};


// Achievements are computed from saved progress, so they need no extra save data.
class AchievementsScreen {
private:
    Renderer rd;
    LevelBackground bg;
    bool bgTried = false;

    static void appendStr(char* dst, int maxLen, const char* src) {
        int len = 0;
        while (len < maxLen - 1 && dst[len] != '\0') {
            len++;
        }
        int i = 0;
        while (src[i] != '\0' && len < maxLen - 1) {
            dst[len++] = src[i++];
        }
        dst[len] = '\0';
    }

    static void appendInt(char* dst, int maxLen, int val) {
        char numBuf[16];
        int n = 0;
        if (val == 0) {
            numBuf[n++] = '0';
        }
        else {
            bool neg = false;
            int v = val;
            if (v < 0) {
                neg = true;
                v = -v;
            }
            char rev[16];
            int r = 0;
            while (v > 0) {
                rev[r++] = static_cast<char>('0' + (v % 10));
                v /= 10;
            }
            if (neg) numBuf[n++] = '-';
            while (r > 0) {
                numBuf[n++] = rev[--r];
            }
        }
        numBuf[n] = '\0';
        appendStr(dst, maxLen, numBuf);
    }

    static bool actCleared(const Progress& p, int act) {
        for (int i = act * 5; i < act * 5 + 5; i++) if (p.stars[i] < 1) return false;
        return true;
    }
    static int threeStarCount(const Progress& p) {
        int n = 0;
        for (int i = 0; i < TOTAL_LEVELS; i++) if (p.stars[i] >= 3) n++;
        return n;
    }

public:
    static const int COUNT = 11;

    static const char* name(int i) {
        const char* n[COUNT] = { "First Heist", "Breach Complete", "Corridor Cleared", "Balanced Mind", "Heart of the Vault",
            "Perfectionist", "Star Collector", "Master Thief", "Survivor", "Iron Vault", "Daily Thief" };
        return n[i];
    }
    static const char* desc(int i) {
        const char* d[COUNT] = { "Complete any campaign level", "Clear all 5 levels of Act 1", "Clear all 5 levels of Act 2",
            "Clear all 5 levels of Act 3", "Clear all 5 levels of Act 4", "Earn 3 stars on any level",
            "Collect 30 stars in total", "Earn 3 stars on all 20 levels", "Survive 60 seconds in Endless Survival",
            "Survive 180 seconds in Endless Survival", "Finish a Daily Challenge" };
        return d[i];
    }
    static bool unlocked(int i, const Progress& p) {
        switch (i) {
        case 0: return p.totalStars() > 0;
        case 1: return actCleared(p, 0);
        case 2: return actCleared(p, 1);
        case 3: return actCleared(p, 2);
        case 4: return actCleared(p, 3);
        case 5: return threeStarCount(p) >= 1;
        case 6: return p.totalStars() >= 30;
        case 7: return threeStarCount(p) >= TOTAL_LEVELS;
        case 8: return p.endlessBest >= 60;
        case 9: return p.endlessBest >= 180;
        case 10: return p.dailyDate > 0;
        }
        return false;
    }
    static int unlockedCount(const Progress& p) {
        int n = 0;
        for (int i = 0; i < COUNT; i++) if (unlocked(i, p)) n++;
        return n;
    }

    void draw(sf::RenderWindow& w, const Progress& prog) {
        w.clear(PAL_BG);
        if (!bgTried) { bg.load(WIN_W, WIN_H); bgTried = true; }
        bg.draw(w, WIN_W, WIN_H);
        rd.text(w, "ACHIEVEMENTS", 38, WIN_W / 2.0f, 60, PAL_TITLE, true);
        char b[100];
        b[0] = '\0';
        appendStr(b, 100, "Unlocked ");
        appendInt(b, 100, unlockedCount(prog));
        appendStr(b, 100, " / ");
        appendInt(b, 100, COUNT);
        rd.text(w, b, 18, WIN_W / 2.0f, 100, PAL_DIM, true);
        for (int i = 0; i < COUNT; i++) {
            bool got = unlocked(i, prog);
            float y = 140.0f + i * 44.0f;
            rd.rect(w, 330, y - 4, 660, 38, sf::Color(20, 12, 30, 190), got ? PAL_GREEN : PAL_PANEL_EDGE, 2.0f);
            rd.text(w, got ? "[X]" : "[ ]", 18, 345, y, got ? PAL_GREEN : PAL_GREY);
            rd.text(w, name(i), 18, 400, y, got ? PAL_TEXT : PAL_GREY);
            rd.text(w, desc(i), 15, 650, y + 2, got ? PAL_DIM : PAL_GREY);
        }
        rd.text(w, "[ESC] back", 16, WIN_W / 2.0f, 680, PAL_DIM, true);
    }
};

#endif