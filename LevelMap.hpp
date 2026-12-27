#ifndef LEVEL_MAP_HPP
#define LEVEL_MAP_HPP

#include <SFML/Graphics.hpp>
#include "Queue.hpp"
#include "SaveManager.hpp"
#include "LevelManager.hpp"
#include "Renderer.hpp"

const int MAP_STATE_ACTIVE = 0;
const int MAP_STATE_BACK = 1;

// Campaign map: four acts (rows) x five levels (columns), stars earned, locked levels.
class LevelMap {
private:
    int selected;
    int currentMapState;
    Renderer rd;
    sf::Texture mapBgTexture;
    sf::Sprite* mapBgSprite;
    bool mapBgLoaded;
    const char* actTitles[4];
    float width, height;

    static void pureCopyStr(char* dst, int maxLen, const char* src) {
        if (maxLen <= 0) return;
        int i = 0;
        while (src[i] != '\0' && i < maxLen - 1) {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
    }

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

    static void appendChar(char* dst, int maxLen, char c) {
        int len = 0;
        while (len < maxLen - 1 && dst[len] != '\0') {
            len++;
        }
        if (len < maxLen - 1) {
            dst[len++] = c;
            dst[len] = '\0';
        }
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

public:
    LevelMap(float w, float h) : selected(0), currentMapState(MAP_STATE_ACTIVE), mapBgSprite(nullptr), width(w), height(h) {
        actTitles[0] = "ACT 1: GENERAL BINARY TREE (The Breach)";
        actTitles[1] = "ACT 2: BINARY SEARCH TREE (The Corridor)";
        actTitles[2] = "ACT 3: AVL TREE (The Self-Balancing Vault)";
        actTitles[3] = "ACT 4: MAX HEAP & HEAP SORT (The Core)";

        mapBgLoaded = mapBgTexture.loadFromFile("map_background.png");
        if (mapBgLoaded) {
            mapBgSprite = new sf::Sprite(mapBgTexture);
            sf::Vector2u ts = mapBgTexture.getSize();
            if (ts.x > 0 && ts.y > 0) {
                mapBgSprite->setScale({ w / static_cast<float>(ts.x), h / static_cast<float>(ts.y) });
            }
        }
    }

    ~LevelMap() {
        delete mapBgSprite;
        mapBgSprite = nullptr;
    }

    LevelMap(const LevelMap&) = delete;
    LevelMap& operator=(const LevelMap&) = delete;

    int getSelectedLevel() const { return selected; }
    int getMapState() const { return currentMapState; }
    void setMapState(int s) { currentMapState = s; }
    void setSelected(int s) { if (s >= 0 && s < TOTAL_LEVELS) selected = s; }

    void handleKeyPress(sf::Keyboard::Key key) {
        using K = sf::Keyboard::Key;
        if (key == K::Left || key == K::A) {
            selected = (selected % 5 == 0) ? selected + 4 : selected - 1;
        }
        else if (key == K::Right || key == K::D) {
            selected = (selected % 5 == 4) ? selected - 4 : selected + 1;
        }
        else if (key == K::Up || key == K::W) {
            selected = selected - 5 >= 0 ? selected - 5 : selected + 15;
        }
        else if (key == K::Down || key == K::S) {
            selected = selected + 5 < TOTAL_LEVELS ? selected + 5 : selected - 15;
        }
        else if (key == K::Escape || key == K::Backspace) {
            currentMapState = MAP_STATE_BACK;
        }
    }

    void draw(sf::RenderWindow& window, const Progress& prog, const LevelManager& lm) {
        if (mapBgLoaded && mapBgSprite) {
            window.draw(*mapBgSprite);
        }
        else {
            window.clear(PAL_BG);
        }

        rd.text(window, "CAMPAIGN MAP: SELECT A LEVEL", 32, width / 2.0f, 34, PAL_TITLE, true);

        char buf[80];
        buf[0] = '\0';
        appendStr(buf, 80, "Total stars: ");
        appendInt(buf, 80, prog.totalStars());
        appendStr(buf, 80, " / ");
        appendInt(buf, 80, TOTAL_LEVELS * 3);
        rd.text(window, buf, 16, width - 190, 34, PAL_DIM);

        for (int a = 0; a < 4; a++) {
            float y = 80.0f + static_cast<float>(a) * 135.0f;
            rd.text(window, actTitles[a], 20, 60, y, PAL_TEXT);

            for (int l = 0; l < 5; l++) {
                int idx = a * 5 + l;
                float x = 60.0f + static_cast<float>(l) * 240.0f;
                bool unlocked = prog.isUnlocked(idx);
                bool sel = (idx == selected);

                sf::Color fill = unlocked ? sf::Color(70, 35, 100, 235) : sf::Color(40, 32, 50, 235);
                sf::Color edge = sel ? PAL_GOLD : (unlocked ? sf::Color(238, 234, 224) : PAL_GREY);
                rd.rect(window, x, y + 30, 220, 80, fill, edge, sel ? 4.0f : 2.0f);

                const LevelDef& d = lm.get(idx);
                pureCopyStr(buf, 80, d.id);
                rd.text(window, buf, 20, x + 10, y + 34, unlocked ? PAL_TEXT : PAL_GREY);

                char t[40];
                pureCopyStr(t, 31, d.title);
                rd.text(window, t, 13, x + 10, y + 62, unlocked ? PAL_DIM : PAL_GREY);

                if (unlocked) {
                    int s = prog.stars[idx];
                    buf[0] = '\0';
                    appendChar(buf, 80, '[');
                    appendChar(buf, 80, s >= 1 ? '*' : ' ');
                    appendStr(buf, 80, "][");
                    appendChar(buf, 80, s >= 2 ? '*' : ' ');
                    appendStr(buf, 80, "][");
                    appendChar(buf, 80, s >= 3 ? '*' : ' ');
                    appendStr(buf, 80, "] ");
                    appendInt(buf, 80, s);
                    appendStr(buf, 80, "/3");
                    rd.text(window, buf, 14, x + 10, y + 85, s > 0 ? PAL_TEXT : PAL_DIM);
                    if (prog.bestScore[idx] > 0) {
                        buf[0] = '\0';
                        appendStr(buf, 80, "Best ");
                        appendInt(buf, 80, prog.bestScore[idx]);
                        rd.text(window, buf, 14, x + 125, y + 85, PAL_DIM);
                    }
                }
                else {
                    rd.text(window, "LOCKED", 14, x + 10, y + 85, PAL_GREY);
                }

                if (sel) {
                    rd.text(window, ">", 22, x - 22, y + 55, PAL_TEXT);
                }
            }
        }

        rd.text(window, "[Arrows/WASD] Navigate   [Enter] Launch   [ESC] Menu", 16, width / 2.0f, height - 24, PAL_DIM, true);
    }
};

#endif