#ifndef MENU_HPP
#define MENU_HPP

#include <SFML/Graphics.hpp>
#include "Queue.hpp"

const int STATE_MAIN_MENU = 0;
const int STATE_CAMPAIGN = 1;
const int STATE_ENDLESS = 2;
const int STATE_SANDBOX = 3;
const int STATE_LEADERBOARD = 4;
const int STATE_SETTINGS = 5;
const int STATE_EXIT = 6;

class Menu {
private:
    int selectedIndex;
    int totalOptions;
    sf::Font font;
    bool fontLoaded;
    sf::Texture backgroundTexture;
    sf::Sprite* backgroundSprite;
    bool backgroundLoaded;
    const char* options[8];
    int currentState;

public:
    Menu(float width, float height) {
        selectedIndex = 0;
        totalOptions = 8;
        currentState = STATE_MAIN_MENU;
        options[0] = "CAMPAIGN MODE (Acts 1-4)";
        options[1] = "ENDLESS SURVIVAL";
        options[2] = "DAILY CHALLENGE";
        options[3] = "SANDBOX / FREE PLAY";
        options[4] = "LEADERBOARD";
        options[5] = "ACHIEVEMENTS";
        options[6] = "SETTINGS";
        options[7] = "EXIT HEIST";

        const char* paths[] = { "arial2.ttf", "data/arial.ttf", "C:/Windows/Fonts/arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf" };
        fontLoaded = false;
        for (int i = 0; i < 4 && !fontLoaded; i++) fontLoaded = font.openFromFile(paths[i]);

        backgroundLoaded = backgroundTexture.loadFromFile("image2.png");
        if (backgroundLoaded) {
            backgroundSprite = new sf::Sprite(backgroundTexture);
            sf::Vector2u ts = backgroundTexture.getSize();
            if (ts.x > 0 && ts.y > 0) backgroundSprite->setScale({ width / (float)ts.x, height / (float)ts.y });
        }
        else backgroundSprite = nullptr;
    }
    ~Menu() { delete backgroundSprite; backgroundSprite = nullptr; }
    Menu(const Menu&) = delete;
    Menu& operator=(const Menu&) = delete;

    void draw(sf::RenderWindow& window) {
        if (backgroundLoaded && backgroundSprite) window.draw(*backgroundSprite);
        else window.clear(sf::Color(30, 20, 45));
        float startY = (float)window.getSize().y / 3.0f;
        float cx = (float)window.getSize().x / 2.0f;
        if (!fontLoaded) return;
        sf::Text title(font);
        title.setString("VAULT HEIST: THE LIVING VAULT");
        title.setCharacterSize(56);
        title.setFillColor(sf::Color(238, 234, 224));
        sf::FloatRect tr = title.getLocalBounds();
        title.setOrigin({ tr.position.x + tr.size.x / 2.0f, tr.position.y + tr.size.y / 2.0f });
        title.setPosition({ cx, startY - 80.0f });
        window.draw(title);
        for (int i = 0; i < totalOptions; i++) {
            sf::Text t(font);
            t.setString(options[i]);
            t.setCharacterSize(24);
            t.setFillColor(i == selectedIndex ? sf::Color(238, 234, 224) : sf::Color(185, 185, 195));
            sf::FloatRect r = t.getLocalBounds();
            t.setOrigin({ r.position.x + r.size.x / 2.0f, r.position.y + r.size.y / 2.0f });
            t.setPosition({ cx, startY + i * 46.0f });
            window.draw(t);
            if (i == selectedIndex) { // text marker so selection is not colour-only
                sf::Text m(font); m.setString(">"); m.setCharacterSize(24); m.setFillColor(sf::Color(238, 234, 224));
                m.setPosition({ cx - r.size.x / 2.0f - 35.0f, startY + i * 46.0f - 16.0f });
                window.draw(m);
            }
        }
    }

    void moveUp() { selectedIndex = selectedIndex - 1 >= 0 ? selectedIndex - 1 : totalOptions - 1; }
    void moveDown() { selectedIndex = selectedIndex + 1 < totalOptions ? selectedIndex + 1 : 0; }
    int getPressedItem() const { return selectedIndex; }
    int getCurrentState() const { return currentState; }

    void handleKeyPress(sf::Keyboard::Key key) {
        if (key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::W) moveUp();
        else if (key == sf::Keyboard::Key::Down || key == sf::Keyboard::Key::S) moveDown();
    }
};

#endif