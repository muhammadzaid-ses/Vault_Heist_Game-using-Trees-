#include <SFML/Graphics.hpp>
#include "Audio.hpp"
#include "Menu.hpp"
#include "BST.hpp"
#include "AVLTree.hpp"
#include "MaxHeap.hpp"
#include "Validator.hpp"
#include "LevelMap.hpp"
#include "GameScreen.hpp"
#include "SandboxScreen.hpp"
#include "EndlessScreen.hpp"
#include "InfoScreens.hpp"
#include "LevelManager.hpp"
#include "SaveManager.hpp"
#include "ScoreSystem.hpp"

// Global application state constants 
const int GLOBAL_STATE_MENU = 0;
const int GLOBAL_STATE_MAP = 1;
const int GLOBAL_STATE_GAME = 2;
const int GLOBAL_STATE_SANDBOX = 3;
const int GLOBAL_STATE_ENDLESS = 4;
const int GLOBAL_STATE_LEADERBOARD = 5;
const int GLOBAL_STATE_SETTINGS = 6;
const int GLOBAL_STATE_ACHIEVEMENTS = 7;

static const char* SAVE_FILE = "save.dat";
static const char* BOARD_FILE = "leaderboard.txt";

// Today's date as YYYYMMDD (UTC) - used as the seed of the Daily Challenge.
// Pure C++ (<chrono> + a days-to-calendar conversion), no C time functions.
// Opens a campaign level (deleting the previous one). The first level of each act shows an explanation card once.
static GameScreen* openLevel(GameScreen* old, const LevelManager& levels, const Progress& progress, int idx) {
    delete old;
    bool showTutorial = (idx % 5 == 0) && progress.stars[idx] == 0;
    return new GameScreen(levels.get(idx), idx, progress.animSpeed100 / 100.0f, progress.animEnabled != 0, showTutorial);
}

static int todayNumber() {
    using namespace std::chrono;
    const long long UTC_OFFSET_HOURS = 0;   // e.g. 5 to make the day change at midnight in UTC+5
    long long hours = duration_cast<std::chrono::hours>(system_clock::now().time_since_epoch()).count() + UTC_OFFSET_HOURS;
    long long z = (hours >= 0 ? hours / 24 : (hours - 23) / 24) + 719468;   // days since 0000-03-01
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    long long doe = z - era * 146097;
    long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400;
    long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long long mp = (5 * doy + 2) / 153;
    long long d = doy - (153 * mp + 2) / 5 + 1;
    long long m = mp < 10 ? mp + 3 : mp - 9;
    if (m <= 2) y++;
    return static_cast<int>(y * 10000 + m * 100 + d);
}

int main() {
    sf::RenderWindow window(sf::VideoMode({ 1320, 720 }), "Vault Heist: The Living Vault", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);

    AudioManager audioMgr;          // one soundtrack + sound effects for the whole game
    g_audio = &audioMgr;
    audioMgr.startMusic();

    Menu mainMenu(1320.0f, 720.0f);
    LevelMap levelMap(1320.0f, 720.0f);
    LeaderboardScreen boardScreen;
    SettingsScreen settingsScreen;
    AchievementsScreen achScreen;
    Renderer errRenderer;

    LevelManager levels;
    bool levelsOk = levels.loadDefault();

    Progress progress;
    progress.load(SAVE_FILE);
    Leaderboard board;
    board.load(BOARD_FILE);
    audioMgr.setVolumes(progress.musicVol, progress.sfxVol);

    GameScreen* gameScreen = nullptr;
    SandboxScreen* sandbox = nullptr;
    EndlessScreen* endless = nullptr;

    int globalState = GLOBAL_STATE_MENU;
    int prevState = globalState;
    float fade = 0.0f;                  // 1 = fully black, fades to 0 after a screen change
    sf::Clock clock;


    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f;

        while (const std::optional<sf::Event> eventOpt = window.pollEvent()) {
            const sf::Event& event = *eventOpt;
            if (event.is<sf::Event::Closed>()) { window.close(); continue; }
            if (const sf::Event::KeyPressed* mk = event.getIf<sf::Event::KeyPressed>()) {
                if (mk->code == sf::Keyboard::Key::F9) { audioMgr.toggleMute(); continue; }   // mute / unmute everything
            }

            if (globalState == GLOBAL_STATE_MENU) {
                if (const sf::Event::KeyPressed* kp = event.getIf<sf::Event::KeyPressed>()) {
                    using K = sf::Keyboard::Key;
                    mainMenu.handleKeyPress(kp->code);
                    if (kp->code == K::Up || kp->code == K::Down || kp->code == K::W || kp->code == K::S) playSfx(SFX_CLICK);
                    if (kp->code == K::Enter) {
                        playSfx(SFX_CONFIRM);
                        int item = mainMenu.getPressedItem();
                        if (item == 0) globalState = GLOBAL_STATE_MAP;
                        else if (item == 1) { delete endless; endless = new EndlessScreen(progress); globalState = GLOBAL_STATE_ENDLESS; }
                        else if (item == 2) { delete endless; endless = new EndlessScreen(progress, todayNumber()); globalState = GLOBAL_STATE_ENDLESS; }
                        else if (item == 3) { delete sandbox; sandbox = new SandboxScreen(progress.animSpeed100 / 100.0f, progress.animEnabled != 0); globalState = GLOBAL_STATE_SANDBOX; }
                        else if (item == 4) globalState = GLOBAL_STATE_LEADERBOARD;
                        else if (item == 5) globalState = GLOBAL_STATE_ACHIEVEMENTS;
                        else if (item == 6) globalState = GLOBAL_STATE_SETTINGS;
                        else window.close();
                    }
                }
            }
            else if (globalState == GLOBAL_STATE_MAP) {
                if (const sf::Event::KeyPressed* kp = event.getIf<sf::Event::KeyPressed>()) {
                    using K = sf::Keyboard::Key;
                    levelMap.handleKeyPress(kp->code);
                    if (kp->code == K::Left || kp->code == K::Right || kp->code == K::Up || kp->code == K::Down ||
                        kp->code == K::A || kp->code == K::D || kp->code == K::W || kp->code == K::S) playSfx(SFX_CLICK);
                    if (kp->code == K::Enter && levelsOk) {
                        int idx = levelMap.getSelectedLevel();
                        if (progress.isUnlocked(idx)) {
                            playSfx(SFX_CONFIRM);
                            gameScreen = openLevel(gameScreen, levels, progress, idx);
                            globalState = GLOBAL_STATE_GAME;
                        }
                        else playSfx(SFX_ERROR);   // locked level
                    }
                    else if (levelMap.getMapState() == MAP_STATE_BACK) {
                        playSfx(SFX_CLICK);
                        levelMap.setMapState(MAP_STATE_ACTIVE);
                        globalState = GLOBAL_STATE_MENU;
                    }
                }
            }
            else if (globalState == GLOBAL_STATE_GAME && gameScreen) gameScreen->handleEvent(event, window);
            else if (globalState == GLOBAL_STATE_SANDBOX && sandbox) sandbox->handleEvent(event, window);
            else if (globalState == GLOBAL_STATE_ENDLESS && endless) endless->handleEvent(event, window);
            else if (globalState == GLOBAL_STATE_LEADERBOARD) {
                if (const sf::Event::KeyPressed* kp = event.getIf<sf::Event::KeyPressed>())
                    if (kp->code == sf::Keyboard::Key::Escape || kp->code == sf::Keyboard::Key::Enter) { playSfx(SFX_CLICK); globalState = GLOBAL_STATE_MENU; }
            }
            else if (globalState == GLOBAL_STATE_ACHIEVEMENTS) {
                if (const sf::Event::KeyPressed* kp = event.getIf<sf::Event::KeyPressed>())
                    if (kp->code == sf::Keyboard::Key::Escape || kp->code == sf::Keyboard::Key::Enter) { playSfx(SFX_CLICK); globalState = GLOBAL_STATE_MENU; }
            }
            else if (globalState == GLOBAL_STATE_SETTINGS) {
                if (const sf::Event::KeyPressed* kp = event.getIf<sf::Event::KeyPressed>())
                    if (settingsScreen.handleKey(kp->code, progress)) { playSfx(SFX_CLICK); progress.save(SAVE_FILE); globalState = GLOBAL_STATE_MENU; }
            }
        }

        // ---- per-frame updates and screen transitions ----
        if (globalState == GLOBAL_STATE_GAME && gameScreen) {
            gameScreen->update(dt);
            int stars, sc;
            if (gameScreen->takeResult(stars, sc)) {
                if (stars > 0) { progress.recordResult(gameScreen->getLevelIndex(), stars, sc); progress.save(SAVE_FILE); }
            }
            int act = gameScreen->takeAction();
            if (act == ACTION_MAP) {
                levelMap.setSelected(gameScreen->getLevelIndex());
                delete gameScreen; gameScreen = nullptr; globalState = GLOBAL_STATE_MAP;
            }
            else if (act == ACTION_NEXT) {
                int next = gameScreen->getLevelIndex() + 1;
                if (next < TOTAL_LEVELS) {
                    levelMap.setSelected(next);
                    gameScreen = openLevel(gameScreen, levels, progress, next);
                }
                else { delete gameScreen; gameScreen = nullptr; globalState = GLOBAL_STATE_MAP; }
            }
        }
        else if (globalState == GLOBAL_STATE_SANDBOX && sandbox) {
            sandbox->update(dt);
            if (sandbox->takeAction() == 1) { delete sandbox; sandbox = nullptr; globalState = GLOBAL_STATE_MENU; }
        }
        else if (globalState == GLOBAL_STATE_ENDLESS && endless) {
            endless->update(dt);
            int s;
            if (endless->takeResult(s)) {
                if (endless->isDaily()) {
                    // Daily Challenge: same seed for everyone today, tracked separately from the main leaderboard
                    int today = todayNumber();
                    if (progress.dailyDate != today) { progress.dailyDate = today; progress.dailyBest = 0; }
                    if (s > progress.dailyBest) progress.dailyBest = s;
                }
                else {
                    board.add(s); board.save(BOARD_FILE);
                    if (s > progress.endlessBest) progress.endlessBest = s;
                    progress.endlessTree[0] = '\0'; // game over: next run starts fresh
                }
                progress.save(SAVE_FILE);
            }
            if (endless->takeAction() == 1) {
                if (!endless->isDaily() && !endless->isOver()) progress.captureTree(endless->getTree()); // save current vault for resuming
                progress.save(SAVE_FILE);
                delete endless; endless = nullptr; globalState = GLOBAL_STATE_MENU;
            }
        }

        // ---- screen change -> fade in from black ----
        if (globalState != prevState) { fade = progress.animEnabled ? 1.0f : 0.0f; prevState = globalState; }

        // ---- drawing ----
        window.clear(sf::Color(30, 20, 45));
        if (globalState == GLOBAL_STATE_MENU) mainMenu.draw(window);
        else if (globalState == GLOBAL_STATE_MAP) {
            if (levelsOk) levelMap.draw(window, progress, levels);
            else {
                errRenderer.text(window, "Could not load data/levels.json", 28, 660, 300, PAL_RED, true);
                errRenderer.text(window, levels.getError(), 18, 660, 350, PAL_TEXT, true);
                errRenderer.text(window, "Run the game from the project folder (the one that contains data/ and arial.ttf). [ESC] back", 16, 660, 400, PAL_DIM, true);
                if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) globalState = GLOBAL_STATE_MENU;
            }
        }
        else if (globalState == GLOBAL_STATE_GAME && gameScreen) gameScreen->draw(window);
        else if (globalState == GLOBAL_STATE_SANDBOX && sandbox) sandbox->draw(window);
        else if (globalState == GLOBAL_STATE_ENDLESS && endless) endless->draw(window);
        else if (globalState == GLOBAL_STATE_LEADERBOARD) boardScreen.draw(window, board, progress);
        else if (globalState == GLOBAL_STATE_SETTINGS) settingsScreen.draw(window, progress);
        else if (globalState == GLOBAL_STATE_ACHIEVEMENTS) achScreen.draw(window, progress);
        if (fade > 0.0f) {
            window.setView(window.getDefaultView());
            sf::RectangleShape veil({ 1320.0f, 720.0f });
            veil.setFillColor(sf::Color(0, 0, 0, (unsigned char)(fade * 255.0f)));
            window.draw(veil);
            fade -= dt * 3.5f;      // about 0.3 s
        }
        window.display();
    }

    progress.save(SAVE_FILE);
    delete gameScreen;
    delete sandbox;
    delete endless;
    return 0;
}