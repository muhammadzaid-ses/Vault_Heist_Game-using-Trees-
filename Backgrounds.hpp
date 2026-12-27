#ifndef BACKGROUNDS_HPP
#define BACKGROUNDS_HPP

#include <SFML/Graphics.hpp>

// Draws a full-window background image behind a level.
// Same image on every level.
class LevelBackground {
private:
    sf::Texture tex;
    sf::Sprite* sprite;
    bool loaded;

public:
    LevelBackground() : sprite(nullptr), loaded(false) {}
    ~LevelBackground() { delete sprite; sprite = nullptr; }
    LevelBackground(const LevelBackground&) = delete;
    LevelBackground& operator=(const LevelBackground&) = delete;

    // One image for ALL levels: level_background.png (falls back to image.png)
    bool load(float winW, float winH) {
        delete sprite; sprite = nullptr;
        loaded = tex.loadFromFile("level_background.png") || tex.loadFromFile("image.png");
        if (!loaded) return false;
        sprite = new sf::Sprite(tex);
        sf::Vector2u ts = tex.getSize();
        if (ts.x > 0 && ts.y > 0)
            sprite->setScale({ winW / (float)ts.x, winH / (float)ts.y });
        return true;
    }

    bool isLoaded() const { return loaded && sprite; }

    // Draw the image, then a dark veil so text/nodes stay readable.
    void draw(sf::RenderWindow& w, float winW, float winH, unsigned char veilAlpha = 140) {
        if (!isLoaded()) return;
        w.setView(w.getDefaultView());
        w.draw(*sprite);
        sf::RectangleShape veil({ winW, winH });
        veil.setFillColor(sf::Color(20, 12, 30, veilAlpha));
        w.draw(veil);
    }
};

#endif