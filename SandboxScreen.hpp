#ifndef SANDBOX_SCREEN_HPP
#define SANDBOX_SCREEN_HPP

#include "GameScreen.hpp"

// Free-form editor: Binary tree / BST / AVL / Max Heap with every operation (spec 2.3, 6.1)
class SandboxScreen {
private:
    Renderer rd;
    LevelBackground bg;
    float animMul = 1.0f;
    TreeCanvas tc;
    EventLog log;
    AnimationController anim;
    BinaryTree gen;
    BST bst;
    AVLTree avl;
    MaxHeap heap;
    Validator val;
    Rng rng;
    int type;               // 0 binary, 1 BST, 2 AVL, 3 Max Heap
    char input[24];
    int inLen;
    char result[220];
    Snapshot snaps[16];
    int snapN;
    int action;
    int selNode;

    BinaryTree* cur() { return type == 0 ? &gen : (type == 1 ? (BinaryTree*)&bst : (BinaryTree*)&avl); }
    static const char* typeName(int t) {
        static const char* n[4] = { "BINARY TREE (general)", "BINARY SEARCH TREE", "AVL TREE", "MAX HEAP" };
        return n[t];
    }

    void freeSnap(Snapshot& s) { if (s.tree) { BinaryTree tmp; tmp.setRoot(s.tree); s.tree = nullptr; } }
    void pushSnap() {
        if (snapN == 16) { freeSnap(snaps[0]); for (int i = 1; i < snapN; i++) snaps[i - 1] = snaps[i]; snapN--; }
        Snapshot& s = snaps[snapN++];
        s.tree = nullptr; s.heapLen = 0; s.heapActive = 0; s.round = type;
        if (type == 3) { s.heapLen = heap.getArrayLen() < 64 ? heap.getArrayLen() : 64; s.heapActive = heap.getHeapSize() < s.heapLen ? heap.getHeapSize() : s.heapLen; for (int i = 0; i < s.heapLen; i++) s.heapData[i] = heap.getData()[i]; }
        else s.tree = BinaryTree::cloneTree(cur()->getRoot());
    }
    void undo() {
        if (snapN == 0) { say("Nothing to undo."); return; }
        Snapshot& s = snaps[--snapN];
        int t = s.round;
        if (t == 3) heap.setState(s.heapData, s.heapLen, s.heapActive);
        else { BinaryTree* b = t == 0 ? &gen : (t == 1 ? (BinaryTree*)&bst : (BinaryTree*)&avl); b->setRoot(s.tree); s.tree = nullptr; }
        type = t; tc.clearModes(); say("Undone.");
    }
    void say(const char* s) { copyStr(result, 220, s); }
    void trimLog() { if (log.size() > 1500) { log.clear(); anim.reset(); } }

    int parse(int* v, int maxN) { return parseInts(input, v, maxN); }

    void listIds(const int* ids, int n, const char* label) {
        char b[220];
        int bp = 0;
        b[0] = '\0';
        appendStr(b, (int)sizeof(b), bp, label);
        appendStr(b, (int)sizeof(b), bp, ":");
        BinaryTree* t = cur();
        for (int i = 0; i < n && bp < 200; i++) {
            TreeNode* nd = t->findById(t->getRoot(), ids[i]);
            appendStr(b, (int)sizeof(b), bp, " ");
            appendInt(b, (int)sizeof(b), bp, nd ? nd->value : -1);
        }
        say(b);
    }

    void doInsert() {
        int v[2]; if (parse(v, 1) < 1) { say("Type a number first."); return; }
        if (type != 0 && (v[0] < 0 || v[0] > 999)) { say("Keys must be in 0..999 (GUI id range)."); return; }
        pushSnap(); trimLog();
        if (type == 3) { heap.setLog(&log); heap.insert(v[0]); heap.setLog(nullptr); say("Inserted into heap (sift-up)."); }
        else if (type == 0) { if (gen.size() >= 100) { say("Tree is full (100 nodes)."); return; } gen.insertLevelOrder(v[0]); say("Inserted at the first free slot (level order)."); }
        else {
            BST* t = type == 1 ? &bst : (BST*)&avl;
            t->setLog(&log); bool ok = t->insert(v[0]); t->setLog(nullptr);
            say(ok ? "Inserted." : "Duplicate key rejected.");
            if (type == 2 && ok) { char b[100]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Inserted. Rotations: "); appendInt(b, (int)sizeof(b), bp, avl.getLastRotations()); } say(b); }
        }
        inLen = 0; input[0] = '\0';
    }

public:
    SandboxScreen(float animSpeed = 1.0f, bool animOn = true) : tc(&rd), rng(2026), type(1), inLen(0), snapN(0), action(0), selNode(-1) {
        bg.load(WIN_W, WIN_H);
        anim.setSpeed(animSpeed);
        animMul = animOn ? 1.0f : 1000.0f;
        input[0] = '\0'; result[0] = '\0';
        for (int i = 0; i < 16; i++) snaps[i].tree = nullptr;
        say("Type a number, then press I (insert), D (delete), S (search)... see the key list below.");
    }
    ~SandboxScreen() { for (int i = 0; i < snapN; i++) freeSnap(snaps[i]); }
    SandboxScreen(const SandboxScreen&) = delete;
    SandboxScreen& operator=(const SandboxScreen&) = delete;

    int takeAction() { int a = action; action = 0; return a; }

    void handleKey(sf::Keyboard::Key key) {
        using K = sf::Keyboard::Key;
        if (key == K::Escape) { action = 1; return; }
        int dg = -1;
        if (key >= K::Num0 && key <= K::Num9) dg = (int)key - (int)K::Num0;
        if (key >= K::Numpad0 && key <= K::Numpad9) dg = (int)key - (int)K::Numpad0;
        if (dg >= 0 && inLen < 20) { input[inLen++] = (char)('0' + dg); input[inLen] = '\0'; return; }
        if ((key == K::Space || key == K::Comma) && inLen < 20) { input[inLen++] = ' '; input[inLen] = '\0'; return; }
        if (key == K::Hyphen && inLen < 20) { input[inLen++] = '-'; input[inLen] = '\0'; return; }
        if (key == K::Backspace) { if (inLen > 0) input[--inLen] = '\0'; return; }
        if (key == K::Tab) { type = (type + 1) % 4; tc.clearModes(); tc.reset(); say("Structure switched."); return; }
        if (key == K::Z) { undo(); return; }
        if (key == K::Equal) { anim.setSpeed(anim.getSpeed() * 1.5f); return; }
        if (key == K::F5) { anim.togglePause(); return; }
        if (key == K::F6) { anim.setSpeed(anim.getSpeed() / 1.5f); return; }
        if (key == K::F7) { tc.fit(); return; }
        int v[2];
        int nv = parse(v, 2);
        if (key == K::I) { doInsert(); return; }
        if (key == K::C) { pushSnap(); if (type == 3) heap.clear(); else cur()->clear(); tc.reset(); say("Cleared."); return; }
        if (key == K::G) {
            pushSnap(); trimLog();
            int vals[40]; for (int i = 0; i < 40; i++) vals[i] = i + 1; shuffleInts(vals, 40, rng);
            if (type == 3) { int a[10]; for (int i = 0; i < 10; i++) a[i] = vals[i]; heap.setState(a, 10, 10); say("Random array loaded (NOT a heap yet). Press B to build."); }
            else {
                cur()->clear(); tc.reset();
                if (type == 0) for (int i = 0; i < 12; i++) gen.insertLevelOrder(vals[i]);
                else { BST* t = type == 1 ? &bst : (BST*)&avl; for (int i = 0; i < 12; i++) t->insert(vals[i]); }
                say("Random 12-node structure generated.");
            }
            return;
        }
        if (key == K::V) {
            bool ok = true;
            if (type == 1) ok = val.validateBST(bst) && val.validateParents(bst);
            else if (type == 2) ok = val.validateAVL(avl);
            else if (type == 0) ok = val.validateParents(gen) && val.validateNoCycles(gen, 1000);
            else ok = val.validateMaxHeap(heap);
            char b[160]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Validator: "); appendStr(b, (int)sizeof(b), bp, ok ? "ALL INVARIANTS HOLD" : "FAILED -"); appendStr(b, (int)sizeof(b), bp, " "); appendStr(b, (int)sizeof(b), bp, ok ? "" : val.getLastError()); }
            say(b); return;
        }
        if (key == K::F1 || key == K::F2 || key == K::F3 || key == K::F4) {
            if (type == 3) { say("Traversals apply to trees."); return; }
            int ids[128], n;
            if (key == K::F1) { cur()->preorder(ids, n); listIds(ids, n, "Preorder"); }
            else if (key == K::F2) { cur()->inorder(ids, n); listIds(ids, n, "Inorder"); }
            else if (key == K::F3) { cur()->postorder(ids, n); listIds(ids, n, "Postorder"); }
            else { cur()->levelOrder(ids, n); listIds(ids, n, "Level order"); }
            return;
        }
        if (key == K::H) {
            if (type == 3) { char b[100]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Heap size "); appendInt(b, (int)sizeof(b), bp, heap.getHeapSize()); appendStr(b, (int)sizeof(b), bp, ", array length "); appendInt(b, (int)sizeof(b), bp, heap.getArrayLen()); } say(b); }
            else { char b[140]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Nodes "); appendInt(b, (int)sizeof(b), bp, cur()->size()); appendStr(b, (int)sizeof(b), bp, " | height "); appendInt(b, (int)sizeof(b), bp, cur()->height(cur()->getRoot())); appendStr(b, (int)sizeof(b), bp, " | diameter "); appendInt(b, (int)sizeof(b), bp, cur()->diameter()); appendStr(b, (int)sizeof(b), bp, " edges"); } say(b); }
            return;
        }
        if (type == 3) {
            if (key == K::E) { pushSnap(); trimLog(); heap.setLog(&log); int m = heap.extractMax(true); heap.setLog(nullptr); char b[80]; if (m == -999999) copyStr(b, (int)sizeof(b), "Heap is empty."); else { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Extracted max "); appendInt(b, (int)sizeof(b), bp, m); appendStr(b, (int)sizeof(b), bp, " (moved to sorted region)."); } say(b); }
            else if (key == K::B) { pushSnap(); trimLog(); heap.setLog(&log); heap.buildMaxHeap(heap.getData(), heap.getArrayLen()); heap.setLog(nullptr); say("Bottom-up Build-Max-Heap done."); }
            else if (key == K::O) { pushSnap(); trimLog(); int a[64]; int n = heap.getArrayLen(); for (int i = 0; i < n; i++) a[i] = heap.getData()[i]; heap.setLog(&log); heap.heapSort(a, n); heap.setLog(nullptr); say("Heap Sort complete: array sorted ascending."); }
            else if (key == K::D && nv >= 1) { say("Max Heap deletes only the maximum: use E."); }
            return;
        }
        if (type == 0) { if (key == K::M) { pushSnap(); gen.mirror(); say("Mirrored."); } return; }
        BST* t = type == 1 ? &bst : (BST*)&avl;
        if (key == K::D && nv >= 1) { pushSnap(); trimLog(); t->setLog(&log); bool ok = t->remove(v[0]); t->setLog(nullptr); say(ok ? "Deleted." : "Key not found."); inLen = 0; input[0] = '\0'; }
        else if (key == K::S && nv >= 1) { trimLog(); t->setLog(&log); TreeNode* f = t->search(v[0]); t->setLog(nullptr); say(f ? "Found." : "Not found."); }
        else if (key == K::K && nv >= 1) { int r = type == 2 ? avl.kth(v[0]) : bst.kthSmallest(v[0]); char b[80]; if (r < 0) copyStr(b, (int)sizeof(b), "k out of range"); else { int bp = 0; b[0] = '\0'; appendInt(b, (int)sizeof(b), bp, v[0]); appendStr(b, (int)sizeof(b), bp, "-th smallest = "); appendInt(b, (int)sizeof(b), bp, r); } say(b); }
        else if (key == K::N && nv >= 1) { if (type == 2) { char b[80]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "rank("); appendInt(b, (int)sizeof(b), bp, v[0]); appendStr(b, (int)sizeof(b), bp, ") = "); appendInt(b, (int)sizeof(b), bp, avl.rank(v[0])); appendStr(b, (int)sizeof(b), bp, " keys <= it"); } say(b); } else say("rank uses subtree sizes: switch to AVL (Tab)."); }
        else if (key == K::Q && nv >= 2) { int out[128], cnt, visited; trimLog(); t->setLog(&log); t->rangeQuery(v[0], v[1], out, cnt, visited); t->setLog(nullptr); char b[200]; int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "Range ["); appendInt(b, (int)sizeof(b), bp, v[0]); appendStr(b, (int)sizeof(b), bp, ","); appendInt(b, (int)sizeof(b), bp, v[1]); appendStr(b, (int)sizeof(b), bp, "] -> "); appendInt(b, (int)sizeof(b), bp, cnt); appendStr(b, (int)sizeof(b), bp, " keys (visited "); appendInt(b, (int)sizeof(b), bp, visited); appendStr(b, (int)sizeof(b), bp, "):"); for (int i = 0; i < cnt && bp < 180; i++) { appendStr(b, (int)sizeof(b), bp, " "); appendInt(b, (int)sizeof(b), bp, out[i]); } say(b); }
        else if ((key == K::LBracket || key == K::RBracket) && nv >= 1) { pushSnap(); avl.setLog(&log); bool ok = type == 2 ? avl.rotateAt(v[0], key == K::LBracket) : false; avl.setLog(nullptr); say(ok ? "Rotated." : "Rotation needs AVL (Tab) and an existing key with the required child."); }
        else if (key == K::U && type == 1) { TreeNode* s = bst.successor(nv >= 1 ? v[0] : -1); char b[80]; if (s) { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "successor = "); appendInt(b, (int)sizeof(b), bp, s->value); } else copyStr(b, (int)sizeof(b), "no successor"); say(b); }
        else if (key == K::P && type == 1) { TreeNode* s = bst.predecessor(nv >= 1 ? v[0] : 100000); char b[80]; if (s) { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "predecessor = "); appendInt(b, (int)sizeof(b), bp, s->value); } else copyStr(b, (int)sizeof(b), "no predecessor"); say(b); }
        else if (key == K::M && type != 0) say("Mirroring breaks BST ordering: use the Binary Tree type.");
    }

    void handleEvent(const sf::Event& ev, sf::RenderWindow& window) {
        if (const sf::Event::KeyPressed* kp = ev.getIf<sf::Event::KeyPressed>()) { handleKey(kp->code); return; }
        if (const sf::Event::MouseWheelScrolled* mw = ev.getIf<sf::Event::MouseWheelScrolled>()) { tc.onWheel(mw->delta, mw->position); return; }
        if (const sf::Event::MouseMoved* mm = ev.getIf<sf::Event::MouseMoved>()) { tc.moveDrag(mm->position); return; }
        if (ev.is<sf::Event::MouseButtonReleased>()) { tc.endDrag(); return; }
        if (const sf::Event::MouseButtonPressed* mb = ev.getIf<sf::Event::MouseButtonPressed>()) {
            if (mb->button != sf::Mouse::Button::Left) return;
            if (!tc.insideCanvas(mb->position)) return;
            int id = tc.hit(window, mb->position);
            if (id < 0) { tc.startDrag(mb->position); return; }
            tc.clearModes(); selNode = id; tc.setMode(id, NM_SELECTED);
            if (type != 3) { TreeNode* n = cur()->findById(cur()->getRoot(), id); if (n) { { int bp = 0; input[0] = '\0'; appendInt(input, (int)sizeof(input), bp, n->value); } inLen = 0; while (input[inLen] != '\0') inLen++; } }
        }
    }

    void update(float dt) {
        int n = anim.update(dt * animMul, log.size());
        for (int i = anim.getPlayhead() - n; i < anim.getPlayhead(); i++) {
            if (i < 0) continue;
            const Event& e = log.get(i);
            if (e.type == EV_VISIT || e.type == EV_COMPARE) tc.flash(e.a, NM_VISITED);
            else if (e.type == EV_INSERT) { tc.flash(e.a, NM_OK, 1.0f); playSfx(SFX_INSERT); }
            else if (e.type == EV_UNLINK || e.type == EV_EXTRACT_MAX) playSfx(SFX_DELETE);
            else if (e.type == EV_ROTATE) tc.flash(e.b, NM_WARN, 1.2f);
            else if (e.type == EV_SWAP_VALUE) { tc.flash(e.a, NM_SELECTED, 1.0f); tc.flash(e.b, NM_SELECTED, 1.0f); }
            else if (e.type == EV_HEAP_SWAP) { tc.flash(e.a, NM_SELECTED, 0.9f); tc.flash(e.b, NM_SELECTED, 0.9f); }
            else if (e.type == EV_MARK_SORTED) tc.flash(e.a, NM_OK, 1.2f);
            else if (e.type == EV_BALANCE_ALERT) tc.flash(e.a, NM_WRONG, 1.0f);
            else if (e.type == EV_HIGHLIGHT_SUBTREE) tc.flash(e.a, e.b == HL_SKIPPED ? NM_SKIPPED : (e.b == HL_RESULT ? NM_OK : NM_VISITED), 1.2f);
        }
        if (type == 3) tc.layoutHeapView(heap.getData(), heap.getHeapSize());
        else {
            tc.layoutTree(cur()->getRoot());
            if (type == 2) for (int i = 0; i < tc.count; i++) { TreeNode* nd = avl.findById(avl.getRoot(), tc.coords[i].id); if (nd) { char b[10]; { int bp = 0; b[0] = '\0'; appendStr(b, (int)sizeof(b), bp, "bf="); int sv = avl.balanceFactor(nd); if (sv >= 0) appendStr(b, (int)sizeof(b), bp, "+"); appendInt(b, (int)sizeof(b), bp, sv); } tc.setBadge(nd->id, b); } }
        }
        tc.update(dt);
    }

    void draw(sf::RenderWindow& w) {
        w.clear(PAL_BG);
        bg.draw(w, WIN_W, WIN_H);
        char buf[200];
        {
            int bp = 0;
            buf[0] = '\0';
            appendStr(buf, (int)sizeof(buf), bp, "SANDBOX - ");
            appendStr(buf, (int)sizeof(buf), bp, typeName(type));
            appendStr(buf, (int)sizeof(buf), bp, "   [Tab] switch structure");
        }
        rd.text(w, buf, 24, WIN_W / 2.0f, 26, PAL_TITLE, true);
        rd.text(w, "Input:", 16, 20, 62, PAL_TEXT);
        rd.rect(w, 80, 54, 260, 30, sf::Color(20, 12, 30), PAL_GOLD, 2.0f);
        rd.text(w, inLen ? input : "type digits", 15, 88, 60, inLen ? PAL_TEXT : PAL_GREY);
        if (type == 2) { { int bp = 0; buf[0] = '\0'; appendStr(buf, (int)sizeof(buf), bp, "Rotations "); appendInt(buf, (int)sizeof(buf), bp, (int)avl.getRotationCount()); appendStr(buf, (int)sizeof(buf), bp, " | comparisons "); appendInt(buf, (int)sizeof(buf), bp, (int)avl.getComparisons()); } rd.text(w, buf, 14, 20, 82, PAL_DIM); }
        rd.text(w, result, 15, 360, 60, PAL_TEXT);
        tc.draw(w);
        if (type == 3) {
            int n = heap.getArrayLen(); int modes[64];
            for (int i = 0; i < n && i < 64; i++) modes[i] = tc.effMode(i);
            rd.drawArray(w, heap.getData(), n, heap.getHeapSize(), WIN_W / 2.0f, 512, modes);
        }
        rd.drawLog(w, log, anim.getPlayhead(), 20, 578, 640, 130, 5);
        rd.panel(w, 676, 578, 624, 130, "KEYS");
        const char* help1 = type == 3 ? "[I] insert  [E] extract max  [B] build heap  [O] heap sort  [G] random array" :
            (type == 0 ? "[I] insert (level order)  [M] mirror  [G] random  [F1-F4] traversals  [H] height/diameter" :
                "[I]nsert [D]elete [S]earch [K]th smallest [N] rank [Q] range(lo hi) [U]succ [P]red  [ [ ] ] ] rotate");
        rd.text(w, help1, 13, 688, 600, PAL_TEXT);
        rd.text(w, "[C] clear  [G] random  [V] validate  [Z] undo  [F1-F4] preorder/inorder/postorder/level  [H] stats", 13, 688, 622, PAL_DIM);
        rd.text(w, "[F5] pause  [F6]/[=] slower/faster  [F7] fit view  Click a node to copy its key  [Esc] menu", 13, 688, 644, PAL_DIM);
        sf::Vector2i mp = sf::Mouse::getPosition(w);
        tc.drawTooltip(w, mp, type == 3 ? nullptr : cur());
    }
};

#endif