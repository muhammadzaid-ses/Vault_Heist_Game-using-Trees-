#ifndef ENDLESS_SCREEN_HPP
#define ENDLESS_SCREEN_HPP

#include "GameScreen.hpp"
#include "SaveManager.hpp"

// Endless Survival: operations stream into an UNBALANCED search tree. Every unbalanced room
// raises the alarm each second. Click a room and press L / R to rotate and repair.
// Score = seconds survived while the tree stays valid. Operation rate ramps up.
class EndlessScreen {
private:
    Renderer rd;
    LevelBackground bg;
    float animMul = 1.0f;
    TreeCanvas tc;
    EventLog log;
    AnimationController anim;
    AVLTree tree;
    Validator val;
    Rng rng;
    float alarm, capacity, elapsed, opTimer, interval;
    int selNode, ops;
    bool over, valid, resultSent;
    int action;
    char msg[120];
    float msgTimer;
    bool daily = false;

    void randomOp() {
        int n = tree.size();
        bool doInsert = n < 6 || (n < 28 && rng.range(0, 9) < 7);
        tree.setLog(&log);
        if (doInsert) {
            int key;
            if (rng.range(0, 9) < 4 && tree.findMax()) key = tree.findMax()->value + rng.range(1, 6); else key = rng.range(1, 99);
            if (key > 999) key = 999;
            tree.insertNoBalance(key);
            {
                int bp = 0;
                msg[0] = '\0';
                appendStr(msg, (int)sizeof(msg), bp, "Delivery: insert ");
                appendInt(msg, (int)sizeof(msg), bp, key);
            }
        }
        else {
            int k = rng.range(1, n);
            int key = tree.kthSmallest(k);
            tree.removeNoBalance(key);
            {
                int bp = 0;
                msg[0] = '\0';
                appendStr(msg, (int)sizeof(msg), bp, "Guards remove room ");
                appendInt(msg, (int)sizeof(msg), bp, key);
            }
        }
        tree.setLog(nullptr);
        msgTimer = 2.0f; ops++;
        valid = val.validateBST(tree) && val.validateParents(tree);
        if (log.size() > 1000) { log.clear(); anim.reset(); }
    }
    int countUnbalanced(TreeNode* n) {
        if (!n) return 0;
        int bf = tree.balanceFactor(n);
        return ((bf > 1 || bf < -1) ? 1 : 0) + countUnbalanced(n->left) + countUnbalanced(n->right);
    }

public:
    EndlessScreen(Progress& prog, int dailySeed = 0) : tc(&rd), rng((unsigned int)(dailySeed != 0 ? dailySeed : prog.endlessSeed)), alarm(0), capacity(10), elapsed(0), opTimer(0), interval(3.0f), selNode(-1), ops(0), over(false), valid(true), resultSent(false), action(0), msgTimer(0) {
        bg.load(WIN_W, WIN_H);
        anim.setSpeed(prog.animSpeed100 / 100.0f);
        animMul = prog.animEnabled ? 1.0f : 1000.0f;
        msg[0] = '\0';
        daily = (dailySeed != 0);
        bool resumed = !daily && prog.restoreTree(tree, false) && tree.size() >= 3;
        if (!resumed) { tree.clear(); for (int i = 0; i < 7; i++) tree.insertNoBalance(rng.range(1, 99)); }
        else copyStr(msg, (int)sizeof(msg), "Resumed saved vault (validated).");
        if (daily) copyStr(msg, (int)sizeof(msg), "Daily Challenge: everyone gets the same vault today.");
        else prog.endlessSeed = prog.endlessSeed * 31 + 7;
        msgTimer = 3.0f;
    }

    int takeAction() { int a = action; action = 0; return a; }
    bool isOver() const { return over; }
    bool isDaily() const { return daily; }
    int getScore() const { return (int)elapsed; }
    bool takeResult(int& score) { if (over && !resultSent) { resultSent = true; score = (int)elapsed; return true; } return false; }
    const AVLTree& getTree() const { return tree; }

    void handleKey(sf::Keyboard::Key key) {
        using K = sf::Keyboard::Key;
        if (key == K::Escape || (over && key == K::Enter)) { action = 1; return; }
        if (over) return;
        if (key == K::Space) { anim.togglePause(); return; }
        if (key == K::L || key == K::R) {
            if (selNode < 0) { copyStr(msg, (int)sizeof(msg), "Click a room first."); msgTimer = 2.0f; return; }
            tree.setLog(&log);
            bool ok = tree.rotateAt(selNode, key == K::L);
            tree.setLog(nullptr);
            if (!ok) { copyStr(msg, (int)sizeof(msg), "That rotation is impossible here."); msgTimer = 2.0f; playSfx(SFX_ERROR); }
            selNode = -1; tc.clearModes();
            valid = val.validateBST(tree) && val.validateParents(tree);
        }
    }

    void handleEvent(const sf::Event& ev, sf::RenderWindow& window) {
        if (const sf::Event::KeyPressed* kp = ev.getIf<sf::Event::KeyPressed>()) { handleKey(kp->code); return; }
        if (const sf::Event::MouseWheelScrolled* mw = ev.getIf<sf::Event::MouseWheelScrolled>()) { tc.onWheel(mw->delta, mw->position); return; }
        if (const sf::Event::MouseMoved* mm = ev.getIf<sf::Event::MouseMoved>()) { tc.moveDrag(mm->position); return; }
        if (ev.is<sf::Event::MouseButtonReleased>()) { tc.endDrag(); return; }
        if (const sf::Event::MouseButtonPressed* mb = ev.getIf<sf::Event::MouseButtonPressed>()) {
            if (mb->button != sf::Mouse::Button::Left || over) return;
            int id = tc.hit(window, mb->position);
            if (id < 0) { tc.startDrag(mb->position); return; }
            tc.clearModes(); selNode = id; tc.setMode(id, NM_SELECTED);
        }
    }

    void update(float dt) {
        int n = anim.update(dt * animMul, log.size());
        for (int i = anim.getPlayhead() - n; i < anim.getPlayhead(); i++) {
            if (i < 0) continue;
            const Event& e = log.get(i);
            if (e.type == EV_INSERT) { tc.flash(e.a, NM_OK, 1.0f); playSfx(SFX_INSERT); }
            else if (e.type == EV_UNLINK || e.type == EV_EXTRACT_MAX) playSfx(SFX_DELETE);
            else if (e.type == EV_ROTATE) tc.flash(e.b, NM_WARN, 1.0f);
        }
        if (msgTimer > 0) msgTimer -= dt;
        if (!over) {
            elapsed += dt; opTimer += dt;
            if (opTimer >= interval) { opTimer = 0; randomOp(); interval = interval * 0.96f; if (interval < 1.0f) interval = 1.0f; }
            int bad = countUnbalanced(tree.getRoot());
            if (bad > 0) alarm += 0.35f * bad * dt; else { alarm -= 0.25f * dt; if (alarm < 0) alarm = 0; }
            if (alarm >= capacity || !valid) { over = true; playSfx(SFX_FAIL); }
        }
        tc.layoutTree(tree.getRoot());
        for (int i = 0; i < tc.count; i++) { TreeNode* nd = tree.findById(tree.getRoot(), tc.coords[i].id); if (nd) { int bf = tree.balanceFactor(nd); char b[10]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "bf="); int sv = bf; if (sv >= 0) appendStr(b, (int)sizeof(b), bp, "+"); appendInt(b, (int)sizeof(b), bp, sv); } tc.setBadge(nd->id, b); if (selNode != nd->id) tc.setMode(nd->id, (bf > 1 || bf < -1) ? NM_WRONG : NM_NORMAL); } }
        tc.update(dt);
    }

    void draw(sf::RenderWindow& w) {
        w.clear(PAL_BG);
        bg.draw(w, WIN_W, WIN_H);
        rd.text(w, daily ? "DAILY CHALLENGE" : "ENDLESS SURVIVAL", 38, WIN_W / 2.0f, 26, PAL_TITLE, true);
        rd.meter(w, 20, 52, 380, 28, (int)alarm, (int)capacity);
        char b[200];
        {
            int bp = 0;
            b[0] = '\0';
            appendStr(b, (int)sizeof(b), bp, "Survived ");
            appendInt(b, (int)sizeof(b), bp, (int)elapsed);
            appendStr(b, (int)sizeof(b), bp, " s | operations ");
            appendInt(b, (int)sizeof(b), bp, ops);
            appendStr(b, (int)sizeof(b), bp, " | new op every ");
            int tn = (int)((interval) * 10.0f + 0.5f);
            appendInt(b, (int)sizeof(b), bp, tn / 10);
            appendStr(b, (int)sizeof(b), bp, ".");
            appendInt(b, (int)sizeof(b), bp, tn % 10);
            appendStr(b, (int)sizeof(b), bp, " s | tree valid: ");
            appendStr(b, (int)sizeof(b), bp, valid ? "YES" : "NO");
        }
        rd.text(w, b, 15, 415, 58, PAL_TEXT);
        rd.text(w, "Red rooms (X) are unbalanced and raise the alarm. Click a room, press [L] rotate left / [R] rotate right to repair.", 14, 20, 84, PAL_TEXT);
        tc.draw(w);
        rd.drawLog(w, log, anim.getPlayhead(), 20, 578, 640, 130, 5);
        rd.panel(w, 676, 578, 624, 130, "STATUS");
        if (msgTimer > 0) rd.text(w, msg, 15, 688, 604, PAL_TEXT);
        rd.text(w, "Rotations are free; the vault never self-balances here.", 14, 688, 630, PAL_DIM);
        rd.text(w, "[Space] pause animation   [Esc] save & menu", 14, 688, 652, PAL_DIM);
        sf::Vector2i mp = sf::Mouse::getPosition(w);
        tc.drawTooltip(w, mp, &tree);
        if (over) {
            rd.card(w, 560, 240, PAL_RED);
            rd.text(w, "THE GUARDS ARRIVED", 28, WIN_W / 2.0f, WIN_H / 2.0f - 60, PAL_RED, true);
            {
                int bp = 0;
                b[0] = '\0';
                appendStr(b, (int)sizeof(b), bp, "You survived ");
                appendInt(b, (int)sizeof(b), bp, (int)elapsed);
                appendStr(b, (int)sizeof(b), bp, " seconds");
            }
            rd.text(w, b, 22, WIN_W / 2.0f, WIN_H / 2.0f - 10, PAL_TEXT, true);
            rd.text(w, "[ENTER] or [ESC] back to menu", 16, WIN_W / 2.0f, WIN_H / 2.0f + 50, PAL_DIM, true);
        }
    }
};

#endif