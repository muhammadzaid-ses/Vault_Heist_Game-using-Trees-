#ifndef GAME_SCREEN_HPP
#define GAME_SCREEN_HPP

#include <SFML/Graphics.hpp>
#include "BST.hpp"
#include "AVLTree.hpp"
#include "MaxHeap.hpp"
#include "Validator.hpp"
#include "LayoutEngine.hpp"
#include "ScoreSystem.hpp"
#include "LevelManager.hpp"
#include "AnimationController.hpp"
#include "Renderer.hpp"
#include "Backgrounds.hpp"
#include "Audio.hpp"

// Act / Game Mode integer constants (kept from the first deliverable)
const int ACT_TYPE_BINARY_TREE = 0;
const int ACT_TYPE_BST = 1;
const int ACT_TYPE_AVL = 2;
const int ACT_TYPE_HEAP = 3;

const int ACTION_NONE = 0;
const int ACTION_MAP = 1;
const int ACTION_NEXT = 2;

const int MAX_SNAPS = 32;

struct Snapshot {
    TreeNode* tree;
    int heapData[64];
    int heapLen, heapActive;
    int round, seqPos, phase, selA, rotStep, uId;
};

class GameTester;

class GameScreen {
    friend class GameTester;
private:
    Renderer rd;
    LevelBackground bg;
    TreeCanvas tc;
    LevelDef def;
    int levelIndex;
    ScoreSystem score;
    EventLog log;
    AnimationController anim;
    bool animOn = true;
    float animMul = 1.0f;       // 1 = normal, 1000 = animations off (events resolve at once)
    float resultTimer = 0.0f;   // drives the congratulation animation
    bool tutorial = false;      // first-level-of-an-act explanation card
    float flashRed = 0.0f;      // red screen flash after a wrong move

    BinaryTree gen;       // Act 1 hidden / working tree
    BinaryTree partial;   // Act 1.2 tree under construction
    BinaryTree expected;  // Act 1.5 target (mirror)
    BST bst;
    AVLTree avl;
    MaxHeap heap;
    Validator validator;

    int state;            // 0 playing, 1 won, 2 failed
    bool pendingWin, pendingFail, resultReady;
    int action;
    char msg[160];
    float msgTimer;
    char objective[160];
    char stripA[170], stripB[170];

    // generic per-level state
    int round, rounds, seqPos, seqLen, phase, selA, rotStep, uId, tKey, tA, tB, kk;
    int seq[64];
    int numBuf, numLen;
    TreeNode* cur;
    int pre[32], inord[32], nArr;
    bool placed[32];
    int spStart[40], spLo[40], spHi[40], spParent[40];
    bool spLeft[40];
    int spTop;
    bool answered[MAXID];
    int insSeq[32], insN, insIdx;
    char roundTrees[3][128];
    int rangeTotal, rangeFound, rangeVisited;
    float bossTimer;
    bool bossShrinkEnabled;
    Snapshot snaps[MAX_SNAPS];
    int snapN;
    float stripX0, stripCell, stripPreY, stripInY;

    // ------------------------------------------------------------------ pure C++ string/number helpers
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

    static void appendLong(char* dst, int maxLen, long val, bool forceSign = false) {
        char numBuf[24];
        int n = 0;
        if (val == 0) {
            if (forceSign) numBuf[n++] = '+';
            numBuf[n++] = '0';
        }
        else {
            bool neg = false;
            long v = val;
            if (v < 0) {
                neg = true;
                v = -v;
            }
            char rev[24];
            int r = 0;
            while (v > 0) {
                rev[r++] = static_cast<char>('0' + (v % 10));
                v /= 10;
            }
            if (neg) numBuf[n++] = '-';
            else if (forceSign) numBuf[n++] = '+';
            while (r > 0) {
                numBuf[n++] = rev[--r];
            }
        }
        numBuf[n] = '\0';
        appendStr(dst, maxLen, numBuf);
    }

    static void appendInt(char* dst, int maxLen, int val, bool forceSign = false) {
        appendLong(dst, maxLen, static_cast<long>(val), forceSign);
    }

    static void appendFloat1(char* dst, int maxLen, float val) {
        if (val < 0.0f) {
            appendChar(dst, maxLen, '-');
            val = -val;
        }
        int scaled = static_cast<int>(val * 10.0f + 0.5f);
        appendInt(dst, maxLen, scaled / 10);
        appendChar(dst, maxLen, '.');
        appendInt(dst, maxLen, scaled % 10);
    }

    static int pureParseInts(const char* str, int* outArr, int maxCount) {
        int count = 0;
        int i = 0;
        while (str[i] != '\0' && count < maxCount) {
            while (str[i] == ' ' || str[i] == '\t' || str[i] == '\r' || str[i] == '\n') {
                i++;
            }
            if (str[i] == '\0') break;

            bool neg = false;
            if (str[i] == '-') {
                neg = true;
                i++;
            }
            else if (str[i] == '+') {
                i++;
            }

            if (str[i] < '0' || str[i] > '9') {
                while (str[i] != '\0' && str[i] != ' ' && str[i] != '\t') i++;
                continue;
            }

            int val = 0;
            while (str[i] >= '0' && str[i] <= '9') {
                val = (val * 10) + (str[i] - '0');
                i++;
            }
            outArr[count++] = neg ? -val : val;
        }
        return count;
    }

    // ------------------------------------------------------------------ helpers
    BinaryTree* activeTree() {
        if (def.act == 1) return &gen;
        if (def.act == 2) return &bst;
        if (def.act == 3) return &avl;
        return nullptr;
    }

    BinaryTree* viewTree() {
        if (def.type == LT_RECONSTRUCT) return &partial;
        return activeTree();
    }

    void say(const char* s, float t = 3.0f) {
        pureCopyStr(msg, 160, s);
        msgTimer = t;
    }

    void penalty(int alarm, int pts, int flashId = -1, const char* text = nullptr) {
        score.addPenalty(alarm, pts);
        flashRed = 1.0f;
        playSfx(SFX_ERROR);
        if (flashId >= 0) tc.flash(flashId, NM_WRONG, 0.8f);
        if (text) say(text);
    }

    void win() { pendingWin = true; }

    void genRandomTree(BinaryTree& t, int n, Rng& r) {
        t.clear();
        int vals[100];
        for (int i = 0; i < 99; i++) vals[i] = i + 1;
        shuffleInts(vals, 99, r);
        TreeNode* pool[64];
        int pc = 0;
        if (n > 60) n = 60;
        pool[pc++] = t.attach(nullptr, true, vals[0]);
        for (int i = 1; i < n; i++) {
            for (int tries = 0; tries < 400; tries++) {
                TreeNode* p = pool[r.range(0, pc - 1)];
                bool left = r.range(0, 1) == 0;
                if (left && !p->left) { pool[pc++] = t.attach(p, true, vals[i]); break; }
                if (!left && !p->right) { pool[pc++] = t.attach(p, false, vals[i]); break; }
            }
            if (pc != i + 1) {
                for (int j = 0; j < pc && pc != i + 1; j++) {
                    if (!pool[j]->left) pool[pc++] = t.attach(pool[j], true, vals[i]);
                    else if (!pool[j]->right) pool[pc++] = t.attach(pool[j], false, vals[i]);
                }
            }
        }
    }

    int valueOfId(BinaryTree* t, int id) {
        TreeNode* n = t->findById(t->getRoot(), id);
        return n ? n->value : -1;
    }

    int countNeedingSwap(TreeNode* n) {
        if (!n) return 0;
        return ((n->left || n->right) ? 1 : 0) + countNeedingSwap(n->left) + countNeedingSwap(n->right);
    }

    int countUnbalanced(TreeNode* n) {
        if (!n) return 0;
        int bf = avl.balanceFactor(n);
        return ((bf > 1 || bf < -1) ? 1 : 0) + countUnbalanced(n->left) + countUnbalanced(n->right);
    }

    int digitOf(sf::Keyboard::Key k) {
        if (k >= sf::Keyboard::Key::Num0 && k <= sf::Keyboard::Key::Num9) {
            return static_cast<int>(k) - static_cast<int>(sf::Keyboard::Key::Num0);
        }
        if (k >= sf::Keyboard::Key::Numpad0 && k <= sf::Keyboard::Key::Numpad9) {
            return static_cast<int>(k) - static_cast<int>(sf::Keyboard::Key::Numpad0);
        }
        return -1;
    }

    // ------------------------------------------------------------------ snapshots (undo)
    void freeSnap(Snapshot& s) {
        if (s.tree) {
            BinaryTree tmp;
            tmp.setRoot(s.tree);
            s.tree = nullptr;
        }
    }

    void clearSnaps() {
        for (int i = 0; i < snapN; i++) freeSnap(snaps[i]);
        snapN = 0;
    }

    void pushSnap() {
        if (snapN == MAX_SNAPS) {
            freeSnap(snaps[0]);
            for (int i = 1; i < snapN; i++) snaps[i - 1] = snaps[i];
            snapN--;
        }
        Snapshot& s = snaps[snapN++];
        s.tree = nullptr;
        s.heapLen = 0;
        s.heapActive = 0;
        BinaryTree* t = activeTree();
        if (t) {
            s.tree = BinaryTree::cloneTree(t->getRoot());
        }
        else {
            s.heapLen = heap.getArrayLen();
            s.heapActive = heap.getHeapSize();
            for (int i = 0; i < s.heapLen && i < 64; i++) s.heapData[i] = heap.getData()[i];
        }
        s.round = round;
        s.seqPos = seqPos;
        s.phase = phase;
        s.selA = selA;
        s.rotStep = rotStep;
        s.uId = uId;
    }

    void undo() {
        if (state != 0) return;
        if (snapN == 0) { say("Nothing to undo."); return; }
        Snapshot& s = snaps[--snapN];
        BinaryTree* t = activeTree();
        if (t) {
            t->setRoot(s.tree);
            s.tree = nullptr;
        }
        else {
            heap.setState(s.heapData, s.heapLen, s.heapActive);
        }
        round = s.round;
        seqPos = s.seqPos;
        phase = s.phase;
        selA = -1;
        rotStep = s.rotStep;
        uId = s.uId;
        tc.clearModes();
        say("Undone (alarm is not refunded).");
    }

    // ------------------------------------------------------------------ setup per level
    void setup() {
        log.clear();
        anim.reset();
        tc.reset();
        clearSnaps();
        gen.clear();
        partial.clear();
        expected.clear();
        bst.clear();
        avl.clear();
        heap.clear();
        gen.setLog(nullptr);
        bst.setLog(nullptr);
        avl.setLog(nullptr);
        heap.setLog(nullptr);

        state = 0;
        resultTimer = 0.0f;
        pendingWin = pendingFail = false;
        msg[0] = '\0';
        msgTimer = 0.0f;
        round = rounds = seqPos = seqLen = phase = rotStep = uId = tKey = tA = tB = kk = 0;
        selA = -1;
        numBuf = 0;
        numLen = 0;
        cur = nullptr;
        spTop = 0;
        insN = insIdx = 0;
        rangeTotal = rangeFound = rangeVisited = 0;
        bossTimer = 0.0f;
        bossShrinkEnabled = false;

        for (int i = 0; i < MAXID; i++) answered[i] = false;
        stripA[0] = stripB[0] = '\0';
        objective[0] = '\0';

        Rng r(static_cast<unsigned int>(def.seed));
        int opt = 1;
        switch (def.type) {
        case LT_TRAVERSAL: opt = setupTraversal(r); break;
        case LT_RECONSTRUCT: opt = setupReconstruct(r); break;
        case LT_HEIGHTS: opt = setupHeights(r); break;
        case LT_LCA: opt = setupLca(r); break;
        case LT_MIRROR: opt = setupMirror(r); break;
        case LT_BST_SEARCH:
        case LT_BST_INSERT:
        case LT_BST_BOSS: opt = setupBstWalk(r); break;
        case LT_BST_DELETE: opt = setupDelete(r); break;
        case LT_BST_RANGE: opt = setupRange(r); break;
        case LT_AVL_BADGES:
        case LT_AVL_SINGLE:
        case LT_AVL_DOUBLE: opt = setupAvlRepair(); break;
        case LT_AVL_PREDICT: opt = setupPredict(); break;
        case LT_AVL_KTH: opt = setupKth(r); break;
        default: opt = setupHeap(); break;
        }

        score.init(opt);
        if (def.type == LT_BST_SEARCH || def.type == LT_BST_INSERT || def.type == LT_BST_BOSS || def.type == LT_AVL_KTH) {
            score.addStep(1);
        }
        if (def.capacity > 0) score.setCapacity(def.capacity);
        if (def.type == LT_BST_BOSS) bossShrinkEnabled = true;
    }

    static const char* travName(int r) {
        static const char* n[4] = {
            "PREORDER (root, left, right)",
            "INORDER (left, root, right)",
            "POSTORDER (left, right, root)",
            "LEVEL ORDER (top to bottom, left to right)"
        };
        return n[r & 3];
    }

    int setupTraversal(Rng& r) {
        genRandomTree(gen, def.size, r);
        round = 0;
        rounds = 4;
        startTraversalRound();
        return 4 * gen.size();
    }

    void startTraversalRound() {
        int tmp[64], n = 0;
        if (round == 0) gen.preorder(tmp, n);
        else if (round == 1) gen.inorder(tmp, n);
        else if (round == 2) gen.postorder(tmp, n);
        else gen.levelOrder(tmp, n);

        for (int i = 0; i < n; i++) seq[i] = tmp[i];
        seqLen = n;
        seqPos = 0;
        tc.clearModes();

        objective[0] = '\0';
        appendStr(objective, 160, "Round ");
        appendInt(objective, 160, round + 1);
        appendStr(objective, 160, "/4: click rooms in ");
        appendStr(objective, 160, travName(round));
    }

    int setupReconstruct(Rng& r) {
        genRandomTree(gen, def.size, r);
        int tmp[64], n;
        gen.preorder(tmp, n);
        nArr = n;
        for (int i = 0; i < n; i++) pre[i] = valueOfId(&gen, tmp[i]);
        gen.inorder(tmp, n);
        for (int i = 0; i < n; i++) {
            inord[i] = valueOfId(&gen, tmp[i]);
            placed[i] = false;
        }
        spStart[0] = 0;
        spLo[0] = 0;
        spHi[0] = nArr - 1;
        spParent[0] = -1;
        spLeft[0] = true;
        spTop = 1;

        pureCopyStr(objective, 160, "Rebuild the tree: click the INORDER entry that is the root of the highlighted range");
        return nArr;
    }

    int setupHeights(Rng& r) {
        genRandomTree(gen, def.size, r);
        int tmp[64], n;
        gen.postorder(tmp, n);
        for (int i = 0; i < n; i++) seq[i] = tmp[i];
        seqLen = n;
        seqPos = 0;
        phase = 0;
        tc.setMode(seq[0], NM_TARGET);
        pureCopyStr(objective, 160, "Type the height of the gold room (leaf = 1), ENTER to submit");
        return n + 1;
    }

    int setupLca(Rng& r) {
        genRandomTree(gen, def.size, r);
        int n = gen.size();
        do {
            tA = r.range(1, n);
            tB = r.range(1, n);
        } while (tA == tB || gen.lca(tA, tB)->id == tA || gen.lca(tA, tB)->id == tB);

        tc.setMode(tA, NM_TARGET);
        tc.setMode(tB, NM_TARGET);
        phase = 0;
        pureCopyStr(objective, 160, "Click the room where the two gold routes meet (LCA)");
        return 2;
    }

    int setupMirror(Rng& r) {
        genRandomTree(gen, def.size, r);
        expected.setRoot(BinaryTree::cloneTree(gen.getRoot()));
        expected.mirror();
        pureCopyStr(objective, 160, "Click rooms to swap their children until the tree is mirrored");
        return countNeedingSwap(gen.getRoot());
    }

    void buildBstKeys(Rng& r, int n) {
        int vals[100];
        for (int i = 0; i < 99; i++) vals[i] = i + 1;
        shuffleInts(vals, 99, r);
        for (int i = 0; i < n; i++) bst.insert(vals[i]);
    }

    int setupBstWalk(Rng& r) {
        if (def.type == LT_BST_BOSS) {
            for (int i = 1; i <= def.size; i++) bst.insert(i);
            tKey = def.size;
        }
        else {
            buildBstKeys(r, def.size);
            if (def.type == LT_BST_SEARCH) {
                int best = -1, bestDepth = -1;
                for (int t = 0; t < 4; t++) {
                    int pick = static_cast<int>(bst.kthSmallest(r.range(1, bst.size())));
                    int d = bst.depthOf(pick);
                    if (d > bestDepth) {
                        bestDepth = d;
                        best = pick;
                    }
                }
                tKey = best;
            }
            else {
                do {
                    tKey = r.range(1, 99);
                } while (bst.findNode(tKey));
            }
        }

        cur = bst.getRoot();
        score.init(1);
        int opt = 0;
        TreeNode* c = bst.getRoot();
        while (c) {
            opt++;
            if (tKey == c->value) break;
            c = tKey < c->value ? c->left : c->right;
        }
        score.init(opt);
        score.addStep(1);
        tc.setMode(cur->id, NM_VISITED);

        objective[0] = '\0';
        if (def.type == LT_BST_INSERT) {
            appendStr(objective, 160, "Insert key ");
            appendInt(objective, 160, tKey);
            appendStr(objective, 160, ": LEFT / RIGHT at each room");
        }
        else {
            appendStr(objective, 160, "Reach key ");
            appendInt(objective, 160, tKey);
            appendStr(objective, 160, ": LEFT / RIGHT at each room");
        }

        if (def.type == LT_BST_BOSS) {
            bossTimer = 0.0f;
            score.setCapacity((3 * opt + 1) / 2 + 2);
        }
        return opt;
    }

    void startDeleteRound() {
        tc.clearModes();
        int want = round == 0 ? 1 : (round == 1 ? 2 : 3);
        int tmp[64], n;
        bst.preorder(tmp, n);
        int start = (def.seed * 7 + round * 13) % (n > 0 ? n : 1);
        int chosen = -1;
        for (int i = 0; i < n; i++) {
            int id = tmp[(start + i) % n];
            if (bst.deleteCase(id) == want) {
                chosen = id;
                break;
            }
        }
        if (chosen < 0) chosen = tmp[start % n];
        tKey = chosen;
        tc.setMode(tKey, NM_TARGET);

        objective[0] = '\0';
        appendStr(objective, 160, "Round ");
        appendInt(objective, 160, round + 1);
        appendStr(objective, 160, "/3: how is room ");
        appendInt(objective, 160, tKey);
        appendStr(objective, 160, " removed? 1=leaf 2=one child 3=two children");
    }

    int setupDelete(Rng& r) {
        for (int attempt = 0; attempt < 300; attempt++) {
            bst.clear();
            Rng r2(static_cast<unsigned int>(def.seed + attempt));
            buildBstKeys(r2, def.size);
            int tmp[64], n;
            bst.preorder(tmp, n);
            bool has2 = false, has3 = false;
            for (int i = 0; i < n; i++) {
                int c = bst.deleteCase(tmp[i]);
                if (c == 2) has2 = true;
                if (c == 3) has3 = true;
            }
            if (has2 && has3) break;
        }
        (void)r;
        round = 0;
        rounds = 3;
        startDeleteRound();
        return 3;
    }

    int setupRange(Rng& r) {
        int total = 0;
        for (int attempt = 0; attempt < 200; attempt++) {
            bst.clear();
            Rng r2(static_cast<unsigned int>(def.seed + attempt));
            buildBstKeys(r2, def.size);
            int tmp[64], n;
            bst.inorder(tmp, n);
            total = 0;
            for (int i = 0; i < n; i++) {
                if (tmp[i] >= def.p1 && tmp[i] <= def.p2) total++;
            }
            if (total >= 3 && total <= 8) break;
        }
        (void)r;
        rangeTotal = total;
        rangeFound = 0;

        objective[0] = '\0';
        appendStr(objective, 160, "Click every room with key in [");
        appendInt(objective, 160, def.p1);
        appendStr(objective, 160, ", ");
        appendInt(objective, 160, def.p2);
        appendStr(objective, 160, "]");
        return total;
    }

    void loadRoundTree(int idx) {
        avl.clear();
        avl.deserialize(roundTrees[idx], true);
        tc.clearModes();
        selA = -1;
    }

    int setupAvlRepair() {
        rounds = 0;
        int k = 0;
        for (int i = 0; ; i++) {
            char c = def.tree[i];
            if (c == '|' || c == '\0') {
                roundTrees[rounds][k] = '\0';
                rounds++;
                k = 0;
                if (c == '\0' || rounds >= 3) break;
            }
            else if (k < 127) {
                roundTrees[rounds][k++] = c;
            }
        }
        round = 0;
        loadRoundTree(0);

        if (def.type == LT_AVL_BADGES) {
            rangeTotal = countUnbalanced(avl.getRoot());
            rangeFound = 0;
            objective[0] = '\0';
            appendStr(objective, 160, "Click every room with |balance factor| > 1  (");
            appendInt(objective, 160, rangeTotal);
            appendStr(objective, 160, " to find)");
            return rangeTotal;
        }
        if (def.type == LT_AVL_SINGLE) {
            pureCopyStr(objective, 160, "Click the unbalanced room, then press L (rotate left) or R (rotate right)");
            return rounds;
        }
        phase = 0;
        pureCopyStr(objective, 160, "Identify the case: 1=LL 2=RR 3=LR 4=RL");
        return rounds * 3;
    }

    int setupPredict() {
        insN = pureParseInts(def.values, insSeq, 32);
        insIdx = 0;
        pureCopyStr(objective, 160, "Predict the rotation for the next insert: 0=none 1=LL 2=RR 3=LR 4=RL");
        return insN;
    }

    int setupKth(Rng& r) {
        int vals[100];
        for (int i = 0; i < 99; i++) vals[i] = i + 1;
        shuffleInts(vals, 99, r);
        for (int i = 0; i < def.size; i++) avl.insert(vals[i]);
        kk = def.p1;
        int n = avl.size();
        tKey = avl.kth(n - kk + 1);
        cur = avl.getRoot();
        int opt = avl.depthOf(tKey) + 1;
        score.init(opt);
        score.addStep(1);
        tc.setMode(cur->id, NM_VISITED);
        bool ok = validator.validateAVL(avl);

        objective[0] = '\0';
        appendStr(objective, 160, "Find the ");
        appendInt(objective, 160, def.p1);
        appendStr(objective, 160, "-th MOST valuable key. LEFT / RIGHT, ENTER = steal. Sizes validated: ");
        appendStr(objective, 160, ok ? "OK" : "ERROR");
        return opt;
    }

    int setupHeap() {
        int vals[64];
        int n = pureParseInts(def.values, vals, 64);
        heap.setState(vals, n, n);
        phase = heap.isMaxHeap() ? 1 : 0;
        if (def.type == LT_HEAP_BUILD || def.type == LT_HEAP_REPAIR) phase = 0;

        int copy[64];
        for (int i = 0; i < n; i++) copy[i] = vals[i];
        long c, s, bs;
        MaxHeap::buildArray(copy, n, c, bs);
        int opt;
        if (def.type == LT_HEAP_BUILD || def.type == LT_HEAP_REPAIR) {
            opt = bs < 1 ? 1 : static_cast<int>(bs);
        }
        else {
            for (int i = 0; i < n; i++) copy[i] = vals[i];
            MaxHeap::heapSortArray(copy, n, c, s);
            opt = static_cast<int>(s) + 1;
            if (def.type == LT_HEAP_RACE && bs < 1) opt++;
        }

        switch (def.type) {
        case LT_HEAP_BUILD:
            pureCopyStr(objective, 160, "Build a Max Heap: swap parent/child pairs (click two cells)");
            break;
        case LT_HEAP_REPAIR:
            pureCopyStr(objective, 160, "Repair the heap: sift the bad element down");
            break;
        case LT_HEAP_EXTRACT:
            pureCopyStr(objective, 160, "E = extract max, then repair by swaps; repeat until sorted");
            break;
        case LT_HEAP_RACE:
            pureCopyStr(objective, 160, "B = build heap, then E repeatedly (auto-heapify). Beat the alarm");
            break;
        default:
            pureCopyStr(objective, 160, "Sort ascending: build heap by swaps, then E + repair until sorted");
            break;
        }
        return opt;
    }

    // ------------------------------------------------------------------ event visuals
    void markSubtree(TreeNode* n, int mode) {
        if (!n) return;
        tc.setMode(n->id, mode);
        markSubtree(n->left, mode);
        markSubtree(n->right, mode);
    }

    void playEvent(const Event& e) {
        BinaryTree* t = activeTree();
        switch (e.type) {
        case EV_VISIT:
        case EV_COMPARE: tc.flash(e.a, NM_VISITED); break;
        case EV_INSERT: tc.flash(e.a, NM_OK, 1.0f); playSfx(SFX_INSERT); break;
        case EV_UNLINK: playSfx(SFX_DELETE); break;
        case EV_SWAP_VALUE:
            tc.flash(e.a, NM_SELECTED, 1.0f);
            tc.flash(e.b, NM_SELECTED, 1.0f);
            break;
        case EV_ROTATE: tc.flash(e.b, NM_WARN, 1.2f); break;
        case EV_BALANCE_ALERT: tc.flash(e.a, NM_WRONG, 1.0f); break;
        case EV_HIGHLIGHT_SUBTREE:
            if (e.b == HL_SKIPPED && t) markSubtree(t->findById(t->getRoot(), e.a), NM_SKIPPED);
            else tc.flash(e.a, e.b == HL_RESULT ? NM_OK : NM_VISITED, 1.0f);
            break;
        case EV_HEAP_SWAP:
            tc.flash(e.a, NM_SELECTED, 0.9f);
            tc.flash(e.b, NM_SELECTED, 0.9f);
            break;
        case EV_EXTRACT_MAX: tc.flash(0, NM_OK, 0.9f); playSfx(SFX_DELETE); break;
        case EV_MARK_SORTED: tc.flash(e.a, NM_OK, 1.2f); break;
        default: break;
        }
    }

    // ------------------------------------------------------------------ interaction
    void bstMove(bool left) {
        if (!cur) return;
        if (tKey == cur->value) return;
        bool correct = (tKey < cur->value) == left;
        if (!correct) {
            penalty(1, 0, cur->id, left ? "Wrong way: the key is larger - go RIGHT." : "Wrong way: the key is smaller - go LEFT.");
            return;
        }
        log.add(EV_COMPARE, cur->id, tKey, left ? -1 : 1);
        TreeNode* child = left ? cur->left : cur->right;
        if (!child) {
            if (def.type == LT_BST_INSERT) {
                bst.setLog(&log);
                bst.insert(tKey);
                bst.setLog(nullptr);
                tc.flash(tKey, NM_OK, 1.5f);
                say("Stashed! The new room appears at the leaf slot.");
                win();
            }
            return;
        }
        cur = child;
        score.addStep(1);
        tc.setMode(cur->id, NM_VISITED);
        log.add(EV_VISIT, cur->id);
        if (cur->value == tKey && def.type != LT_BST_INSERT) {
            tc.setMode(cur->id, NM_OK);
            win();
        }
    }

    void tryRotate(bool left) {
        if (selA < 0) { say("Click a room first, then press L or R."); return; }
        TreeNode* u = avl.findUnbalanced(avl.getRoot());
        if (!u) return;

        if (def.type == LT_AVL_SINGLE) {
            int req = avl.requiredRotation(u);
            bool ok = selA == u->id && ((req == ROT_LL && !left) || (req == ROT_RR && left));
            if (!ok) {
                penalty(2, 50, selA, "Wrong pivot or rotation: +2 alarm, -50 points.");
                selA = -1;
                tc.clearModes();
                return;
            }
            pushSnap();
            avl.setLog(&log);
            avl.rotateAt(u->value, left);
            avl.setLog(nullptr);
            score.addStep(1);
            selA = -1;
            tc.clearModes();
            afterRepair();
        }
        else if (def.type == LT_AVL_DOUBLE && phase == 1) {
            int pivot, wantLeft;
            TreeNode* uu = avl.findNode(uId);
            if (!uu) return;
            int req = avl.requiredRotation(uu);
            if (rotStep == 0) {
                if (req == ROT_LR) {
                    pivot = uu->left ? uu->left->id : -1;
                    wantLeft = 1;
                }
                else {
                    pivot = uu->right ? uu->right->id : -1;
                    wantLeft = 0;
                }
            }
            else {
                pivot = uu->id;
                wantLeft = (req == ROT_RL || req == ROT_RR) ? 1 : 0;
            }
            if (req != ROT_LR && req != ROT_RL && rotStep == 1) {
                wantLeft = (req == ROT_RR) ? 1 : 0;
            }
            if (selA != pivot || (left ? 1 : 0) != wantLeft) {
                penalty(2, 50, selA, "Wrong pivot or rotation: +2 alarm, -50 points.");
                selA = -1;
                tc.clearModes();
                return;
            }
            pushSnap();
            avl.setLog(&log);
            avl.rotateAt(pivot, left);
            avl.setLog(nullptr);
            score.addStep(1);
            selA = -1;
            tc.clearModes();
            rotStep++;
            if (rotStep == 2) {
                phase = 0;
                rotStep = 0;
                afterRepair();
            }
        }
    }

    void afterRepair() {
        if (!avl.isBalanced()) return;
        round++;
        if (round >= rounds) { say("Vault balanced!"); win(); return; }
        loadRoundTree(round);
        phase = 0;
        rotStep = 0;
        say("Next vault loaded.");
    }

    void heapSelect(int i) {
        if (i < 0 || i >= heap.getArrayLen()) return;
        if (i >= heap.getHeapSize()) { say("That cell is in the sorted region (locked)."); return; }
        if (selA < 0) { selA = i; tc.setMode(i, NM_SELECTED); return; }
        if (selA == i) { tc.setMode(i, NM_NORMAL); selA = -1; return; }

        int p = selA < i ? selA : i;
        int c = selA < i ? i : selA;
        int* d = heap.getData();
        tc.setMode(selA, NM_NORMAL);
        selA = -1;

        if (p == (c - 1) / 2 && d[p] < d[c]) {
            pushSnap();
            heap.setLog(&log);
            heap.swapIdx(p, c);
            heap.setLog(nullptr);
            score.addStep(1);
            afterHeapChange();
        }
        else if (p == (c - 1) / 2) {
            penalty(1, 0, c, "Invalid swap: the parent is already >= its child.");
        }
        else {
            penalty(1, 0, c, "Invalid swap: only a parent and its child may be swapped.");
        }
    }

    void afterHeapChange() {
        if (def.type == LT_HEAP_BUILD || def.type == LT_HEAP_REPAIR) {
            if (heap.isMaxHeap()) { say("Max Heap property restored!"); win(); }
        }
        else if (def.type == LT_HEAP_BOSS && phase == 0 && heap.isMaxHeap()) {
            phase = 1;
            say("Heap built. Now extract with E.");
        }
        if (heap.isFullySorted() && (def.type == LT_HEAP_EXTRACT || def.type == LT_HEAP_BOSS || def.type == LT_HEAP_RACE)) {
            log.add(EV_HEAP_SORT_COMPLETE);
            say("HEAP SORT COMPLETE - Final Vault Unlocked!");
            win();
        }
    }

    void heapExtract() {
        if (heap.getHeapSize() == 0) return;
        if (!heap.isMaxHeap()) {
            penalty(1, 0, -1, "Invalid extraction: the heap property is violated. Repair first.");
            return;
        }
        pushSnap();
        heap.setLog(&log);
        if (def.type == LT_HEAP_RACE) {
            long before = heap.getSwaps();
            heap.extractMax(true);
            long d = heap.getSwaps() - before;
            score.addStep(d < 1 ? 1 : static_cast<int>(d));
        }
        else {
            heap.extractMax(false);
            score.addStep(1);
        }
        heap.setLog(nullptr);
        afterHeapChange();
    }

    void heapAuto(bool build) {
        bool official = (def.type == LT_HEAP_RACE && build);
        if (def.type == LT_HEAP_BOSS) { say("Final vault: do it yourself - no auto tools."); return; }
        pushSnap();
        long before = heap.getSwaps();
        heap.setLog(&log);
        if (build) heap.buildMaxHeap(heap.getData(), heap.getArrayLen());
        else heap.siftDown(0, heap.getHeapSize());
        heap.setLog(nullptr);
        long d = heap.getSwaps() - before;
        score.addStep(d < 1 ? 1 : static_cast<int>(d));
        if (!official) {
            score.useHint();
            say("Auto tool used (counts as a hint: max 2 stars).");
        }
        if (phase == 0 && heap.isMaxHeap() && def.type == LT_HEAP_RACE) phase = 1;
        afterHeapChange();
    }

    void submitNumber() {
        if (numLen == 0) return;
        int v = numBuf;
        numBuf = 0;
        numLen = 0;

        if (def.type == LT_HEIGHTS) {
            if (phase == 0) {
                int id = seq[seqPos];
                TreeNode* n = gen.findById(gen.getRoot(), id);
                int h = gen.height(n);
                if (v == h) {
                    answered[id] = true;
                    char b[10];
                    b[0] = '\0';
                    appendStr(b, 10, "h=");
                    appendInt(b, 10, h);
                    tc.setBadge(id, b);
                    tc.setMode(id, NM_OK);
                    score.addStep(1);
                    seqPos++;
                    if (seqPos >= seqLen) {
                        phase = 1;
                        pureCopyStr(objective, 160, "Now type the DIAMETER (edges on the longest path) and press ENTER");
                    }
                    else {
                        tc.setMode(seq[seqPos], NM_TARGET);
                    }
                }
                else {
                    penalty(1, 0, id, "Not quite: height = 1 + max(height of children).");
                }
            }
            else {
                if (v == gen.diameter()) { score.addStep(1); say("Diameter correct!"); win(); }
                else penalty(1, 0, -1, "Wrong diameter (count EDGES on the longest path).");
            }
        }
        else if (def.type == LT_LCA && phase == 1) {
            if (v == gen.distance(tA, tB)) { score.addStep(1); say("Path length correct!"); win(); }
            else penalty(1, 0, -1, "Wrong path length (count edges between the two gold rooms).");
        }
    }

    // ------------------------------------------------------------------ strip click (reconstruction cells)
    void stripClick(float mx, float my) {
        if (def.type == LT_RECONSTRUCT && spTop > 0) {
            if (my < stripInY || my > stripInY + 46) return;
            int k = static_cast<int>((mx - stripX0) / stripCell);
            if (mx < stripX0 || k < 0 || k >= nArr) return;
            int top = spTop - 1;
            int lo = spLo[top], hi = spHi[top];
            if (k >= lo && k <= hi && inord[k] == pre[spStart[top]]) {
                TreeNode* parent = spParent[top] < 0 ? nullptr : partial.findById(partial.getRoot(), spParent[top]);
                TreeNode* nn = partial.attach(parent, spLeft[top], inord[k]);
                placed[k] = true;
                score.addStep(1);
                tc.flash(nn->id, NM_OK, 1.0f);
                int st = spStart[top], leftCount = k - lo;
                spTop--;
                if (k + 1 <= hi) {
                    spStart[spTop] = st + leftCount + 1;
                    spLo[spTop] = k + 1;
                    spHi[spTop] = hi;
                    spParent[spTop] = nn->id;
                    spLeft[spTop] = false;
                    spTop++;
                }
                if (lo <= k - 1) {
                    spStart[spTop] = st + 1;
                    spLo[spTop] = lo;
                    spHi[spTop] = k - 1;
                    spParent[spTop] = nn->id;
                    spLeft[spTop] = true;
                    spTop++;
                }
                if (spTop == 0) { say("Blueprint decoded!"); win(); }
            }
            else {
                penalty(1, 0, -1, "That is not the root of this sub-vault (the root is the first PREORDER entry of the range).");
            }
        }
    }

    void onNodeClick(int id) {
        switch (def.type) {
        case LT_TRAVERSAL:
            if (seqPos < seqLen && id == seq[seqPos]) {
                tc.setMode(id, NM_OK);
                score.addStep(1);
                seqPos++;
                if (seqPos == seqLen) {
                    round++;
                    if (round >= 4) win();
                    else { startTraversalRound(); say("Next patrol round!"); }
                }
            }
            else {
                penalty(1, 0, id, "Wrong room for this patrol order.");
            }
            break;

        case LT_LCA:
            if (phase == 0) {
                if (id == gen.lca(tA, tB)->id) {
                    int pa[64], la, pb[64], lb;
                    gen.pathTo(tA, pa, la);
                    gen.pathTo(tB, pb, lb);
                    for (int i = 0; i < la; i++) if (pa[i] != tA) tc.setMode(pa[i], NM_VISITED);
                    for (int i = 0; i < lb; i++) if (pb[i] != tB) tc.setMode(pb[i], NM_VISITED);
                    tc.setMode(id, NM_OK);
                    score.addStep(1);
                    phase = 1;
                    pureCopyStr(objective, 160, "Type the path length (edges) between the gold rooms and press ENTER");
                }
                else {
                    penalty(1, 0, id, "Not the meeting room. Look at the paths up to the root.");
                }
            }
            break;

        case LT_MIRROR: {
            TreeNode* n = gen.findById(gen.getRoot(), id);
            if (!n) break;
            if (!n->left && !n->right) { say("Leaf: nothing to swap."); break; }
            pushSnap();
            gen.swapChildren(n);
            score.addStep(1);
            tc.flash(id, NM_OK, 0.8f);
            if (BinaryTree::isSameTree(gen.getRoot(), expected.getRoot())) { say("Perfect mirror!"); win(); }
            break;
        }

        case LT_BST_RANGE: {
            int v = valueOfId(&bst, id);
            if (v >= def.p1 && v <= def.p2 && tc.pmode[id] != NM_OK) {
                tc.setMode(id, NM_OK);
                score.addStep(1);
                rangeFound++;
                if (rangeFound == rangeTotal) {
                    int out[64], cnt, visited;
                    bst.setLog(&log);
                    bst.rangeQuery(def.p1, def.p2, out, cnt, visited);
                    bst.setLog(nullptr);
                    int saved = bst.size() - visited;
                    score.addBonus(saved * 10);

                    char b[120];
                    b[0] = '\0';
                    appendStr(b, 120, "Pruning visited ");
                    appendInt(b, 120, visited);
                    appendStr(b, 120, " of ");
                    appendInt(b, 120, bst.size());
                    appendStr(b, 120, " rooms: bonus +");
                    appendInt(b, 120, saved * 10);
                    say(b, 6.0f);
                    win();
                }
            }
            else {
                penalty(1, 0, id, "That room is outside the range (or already taken).");
            }
            break;
        }

        case LT_AVL_BADGES: {
            TreeNode* n = avl.findById(avl.getRoot(), id);
            if (!n) break;
            int bf = avl.balanceFactor(n);
            if ((bf > 1 || bf < -1) && tc.pmode[id] != NM_OK) {
                tc.setMode(id, NM_WRONG);
                score.addStep(1);
                rangeFound++;
                if (rangeFound == rangeTotal) win();
            }
            else if (tc.pmode[id] != NM_WRONG) {
                penalty(1, 0, id, "That room is within the AVL limit (|bf| <= 1).");
            }
            break;
        }

        case LT_AVL_SINGLE:
        case LT_AVL_DOUBLE:
            if (def.type == LT_AVL_DOUBLE && phase == 0) { say("Identify the case first (keys 1-4)."); break; }
            tc.clearModes();
            selA = id;
            tc.setMode(id, NM_SELECTED);
            break;

        case LT_HEAP_BUILD:
        case LT_HEAP_REPAIR:
        case LT_HEAP_EXTRACT:
        case LT_HEAP_RACE:
        case LT_HEAP_BOSS:
            heapSelect(id);
            break;

        default: break;
        }
    }

    void hintNow() {
        if (state != 0) return;
        score.useHint();
        switch (def.type) {
        case LT_TRAVERSAL:
            if (seqPos < seqLen) tc.flash(seq[seqPos], NM_SELECTED, 2.0f);
            say("Hint: the next room is flashing (hint caps stars at 2).");
            break;
        case LT_RECONSTRUCT:
            say("Hint: preorder lists the root FIRST; find that value in the inorder list - left of it is the left subtree.");
            break;
        case LT_HEIGHTS:
            say("Hint: height = 1 + max(left, right); empty = 0. Diameter = max over nodes of (left height + right height).");
            break;
        case LT_LCA:
            say("Hint: walk both routes upward - the first shared room is the LCA.");
            break;
        case LT_MIRROR:
            say("Hint: swap children at the deepest rooms first; the root last.");
            break;
        case LT_BST_SEARCH:
        case LT_BST_INSERT:
        case LT_BST_BOSS:
            say("Hint: smaller keys go LEFT, larger keys go RIGHT.");
            break;
        case LT_BST_DELETE:
            say("Hint: no children = 1, exactly one child = 2, both children = 3.");
            break;
        case LT_BST_RANGE:
            say("Hint: inorder with pruning - skip left subtrees when key <= lo.");
            break;
        case LT_AVL_BADGES:
            say("Hint: bf = height(left) - height(right); a violation is below -1 or above +1.");
            break;
        case LT_AVL_SINGLE:
        case LT_AVL_DOUBLE:
            say("Hint: left-heavy + left child left-heavy = LL (rotate RIGHT). Mixed signs = double rotation.");
            break;
        case LT_AVL_PREDICT:
            say("Hint: a rotation happens only when some ancestor reaches |bf| = 2.");
            break;
        case LT_AVL_KTH:
            say("Hint: with k = rightSize + 1 the current room is the answer; k <= rightSize -> go RIGHT.");
            break;
        default:
            say("Hint: sift down - swap the parent with its LARGER child.");
            break;
        }
    }

    void reset() { setup(); say("Level reset."); }

public:
    GameScreen(const LevelDef& d, int levelIdx, float animSpeed = 1.0f, bool animEnabled = true, bool showTutorial = false) : rd(), tc(&rd), def(d), levelIndex(levelIdx) {
        tutorial = showTutorial;
        animOn = animEnabled;
        animMul = animEnabled ? 1.0f : 1000.0f;
        bg.load(WIN_W, WIN_H);
        snapN = 0;
        for (int i = 0; i < MAX_SNAPS; i++) snaps[i].tree = nullptr;
        action = ACTION_NONE;
        resultReady = false;
        stripX0 = 0;
        stripCell = 62;
        stripPreY = 478;
        stripInY = 530;
        anim.setSpeed(animSpeed);
        setup();
    }

    ~GameScreen() { clearSnaps(); }
    GameScreen(const GameScreen&) = delete;
    GameScreen& operator=(const GameScreen&) = delete;

    int getLevelIndex() const { return levelIndex; }
    int takeAction() { int a = action; action = ACTION_NONE; return a; }

    bool takeResult(int& stars, int& scoreOut) {
        if (!resultReady) return false;
        resultReady = false;
        stars = state == 1 ? score.getStars() : 0;
        if (state == 1 && stars < 1) stars = 1;
        scoreOut = score.getScore();
        return true;
    }

    void handleKey(sf::Keyboard::Key key) {
        using K = sf::Keyboard::Key;
        if (key == K::Escape) { action = ACTION_MAP; return; }
        if (state != 0) {
            if (key == K::Enter && state == 1) action = ACTION_NEXT;
            else if (key == K::R) reset();
            return;
        }
        if (key == K::Z) { undo(); return; }
        if (key == K::H) { hintNow(); return; }
        if (key == K::F5) { reset(); return; }
        if (key == K::Space) { anim.togglePause(); return; }
        if (key == K::Comma) { anim.stepBack(); return; }
        if (key == K::Period) {
            int n = anim.stepForward(log.size());
            if (n) playEvent(log.get(anim.getPlayhead() - 1));
            return;
        }
        if (key == K::P) { anim.reset(); return; }
        if (key == K::Tab) { tc.fit(); return; }
        if (key == K::Hyphen) { anim.setSpeed(anim.getSpeed() / 1.5f); return; }
        if (key == K::Equal) { anim.setSpeed(anim.getSpeed() * 1.5f); return; }

        bool left = (key == K::Left || key == K::A);
        bool right = (key == K::Right || key == K::D);
        int dg = digitOf(key);

        switch (def.type) {
        case LT_HEIGHTS:
        case LT_LCA:
            if (dg >= 0 && numLen < 3) { numBuf = numBuf * 10 + dg; numLen++; }
            else if (key == K::Backspace && numLen > 0) { numBuf /= 10; numLen--; }
            else if (key == K::Enter) submitNumber();
            break;

        case LT_MIRROR:
            if (key == K::A) {
                pushSnap();
                gen.mirror();
                score.useHint();
                score.addStep(countNeedingSwap(gen.getRoot()) > 0 ? score.getOptimal() : 1);
                say("Auto mirror used (counts as a hint).");
                win();
            }
            break;

        case LT_BST_SEARCH:
        case LT_BST_INSERT:
        case LT_BST_BOSS:
            if (left) bstMove(true);
            else if (right) bstMove(false);
            break;

        case LT_BST_DELETE:
            if (dg >= 1 && dg <= 3) {
                int expectedCase = bst.deleteCase(tKey);
                if (dg == expectedCase) {
                    score.addStep(1);
                    bst.setLog(&log);
                    bst.remove(tKey);
                    bst.setLog(nullptr);
                    round++;
                    if (round >= rounds) { say("All three rooms collapsed!"); win(); }
                    else startDeleteRound();
                }
                else {
                    penalty(1, 0, tKey, "Wrong case. Count the children of the gold room.");
                }
            }
            break;

        case LT_AVL_SINGLE:
            if (key == K::L) tryRotate(true);
            else if (key == K::R) tryRotate(false);
            break;

        case LT_AVL_DOUBLE:
            if (phase == 0) {
                if (dg >= 1 && dg <= 4) {
                    TreeNode* u = avl.findUnbalanced(avl.getRoot());
                    if (u && dg - 1 == avl.requiredRotation(u)) {
                        phase = 1;
                        rotStep = 0;
                        uId = u->id;
                        score.addStep(1);
                        tc.flash(u->id, NM_WARN, 1.5f);
                        say("Case identified. Now rotate: click a room, press L or R.");
                    }
                    else {
                        penalty(1, 0, u ? u->id : -1, "Wrong case. Compare the signs of the balance factors on the path.");
                    }
                }
            }
            else if (key == K::L) {
                tryRotate(true);
            }
            else if (key == K::R) {
                tryRotate(false);
            }
            break;

        case LT_AVL_PREDICT:
            if (dg >= 0 && dg <= 4 && insIdx < insN) {
                int guess = dg == 0 ? -1 : dg - 1;
                AVLTree tmp;
                EventLog tl;
                tmp.setLog(&tl);
                tmp.setRoot(BinaryTree::cloneTree(avl.getRoot()));
                tmp.insert(insSeq[insIdx]);
                int actual = -1;
                for (int i = 0; i < tl.size(); i++) {
                    if (tl.get(i).type == EV_ROTATE) actual = tl.get(i).a;
                }
                score.addStep(1);
                if (guess != actual) {
                    char b[100];
                    b[0] = '\0';
                    appendStr(b, 100, "Wrong prediction: the vault performed ");
                    appendStr(b, 100, actual < 0 ? "no rotation" : rotationName(actual));
                    appendStr(b, 100, ".");
                    penalty(1, 0, -1, b);
                }
                else {
                    say("Correct prediction!");
                }
                avl.setLog(&log);
                avl.insert(insSeq[insIdx]);
                avl.setLog(nullptr);
                insIdx++;
                if (insIdx >= insN) win();
            }
            break;

        case LT_AVL_KTH:
            if (cur && (left || right || key == K::Enter)) {
                int rs = cur->right ? cur->right->size : 0;
                int correct = (kk == rs + 1) ? 0 : (kk <= rs ? 2 : 1);
                int pressed = key == K::Enter ? 0 : (left ? 1 : 2);
                if (pressed != correct) {
                    penalty(1, 0, cur->id, "Wrong move. Compare k with (size of right subtree + 1).");
                    break;
                }
                if (pressed == 0) {
                    tc.setMode(cur->id, NM_OK);
                    say("You stole the right treasure!");
                    win();
                }
                else {
                    if (pressed == 1) kk -= rs + 1;
                    cur = pressed == 1 ? cur->left : cur->right;
                    if (cur) {
                        score.addStep(1);
                        tc.setMode(cur->id, NM_VISITED);
                        log.add(EV_VISIT, cur->id);
                    }
                }
            }
            break;

        case LT_HEAP_BUILD:
        case LT_HEAP_REPAIR:
        case LT_HEAP_EXTRACT:
        case LT_HEAP_RACE:
        case LT_HEAP_BOSS:
            if (key == K::E && def.type != LT_HEAP_BUILD && def.type != LT_HEAP_REPAIR) heapExtract();
            else if (key == K::B) heapAuto(true);
            else if (key == K::F) heapAuto(false);
            break;

        default: break;
        }
    }

    void handleEvent(const sf::Event& ev, sf::RenderWindow& window) {
        if (tutorial) {
            if (const sf::Event::KeyPressed* tk = ev.getIf<sf::Event::KeyPressed>()) {
                if (tk->code == sf::Keyboard::Key::Escape) { action = ACTION_MAP; return; }
                tutorial = false;
                playSfx(SFX_CONFIRM);
            }
            else if (ev.is<sf::Event::MouseButtonPressed>()) { tutorial = false; playSfx(SFX_CONFIRM); }
            return;
        }
        if (const sf::Event::KeyPressed* kp = ev.getIf<sf::Event::KeyPressed>()) { handleKey(kp->code); return; }
        if (const sf::Event::MouseWheelScrolled* mw = ev.getIf<sf::Event::MouseWheelScrolled>()) { tc.onWheel(mw->delta, mw->position); return; }
        if (const sf::Event::MouseMoved* mm = ev.getIf<sf::Event::MouseMoved>()) { tc.moveDrag(mm->position); return; }
        if (ev.is<sf::Event::MouseButtonReleased>()) { tc.endDrag(); return; }
        if (const sf::Event::MouseButtonPressed* mb = ev.getIf<sf::Event::MouseButtonPressed>()) {
            if (mb->button != sf::Mouse::Button::Left || state != 0) return;
            sf::Vector2i p = mb->position;
            if (tc.insideCanvas(p)) {
                int id = tc.hit(window, p);
                if (id >= 0) onNodeClick(id);
                else tc.startDrag(p);
            }
            else if (def.act == 4) {
                int i = rd.arrayAt(static_cast<float>(p.x), static_cast<float>(p.y));
                if (i >= 0) heapSelect(i);
            }
            else {
                stripClick(static_cast<float>(p.x), static_cast<float>(p.y));
            }
        }
    }

    void update(float dt) {
        if (state != 0) resultTimer += dt;
        if (flashRed > 0.0f) flashRed -= dt * 2.5f;
        int n = anim.update(dt * (pendingWin ? 4.0f : 1.0f) * animMul, log.size());
        for (int i = anim.getPlayhead() - n; i < anim.getPlayhead(); i++) {
            if (i >= 0) playEvent(log.get(i));
        }
        if (msgTimer > 0.0f) msgTimer -= dt;
        if (state == 0 && bossShrinkEnabled && def.p1 > 0 && !pendingWin) {
            bossTimer += dt;
            if (bossTimer >= static_cast<float>(def.p1)) {
                bossTimer = 0.0f;
                score.setCapacity(score.getCapacity() - 1);
                say("The guards close in - alarm capacity shrinks!", 1.5f);
            }
        }
        if (state == 0) {
            if (score.isFull()) { pendingFail = true; pendingWin = false; }
            if (pendingFail) { state = 2; resultReady = true; playSfx(SFX_FAIL); }
            else if (pendingWin && (anim.isIdle(log.size()) || anim.isPaused())) {
                state = 1;
                resultReady = true;
                playSfx(SFX_WIN);
                if (def.type == LT_HEAP_BOSS) log.add(EV_HEAP_SORT_COMPLETE);
            }
        }

        if (def.act == 4) {
            tc.layoutHeapView(heap.getData(), heap.getHeapSize());
            for (int i = 0; i < 64; i++) {
                if (i >= heap.getHeapSize() && tc.pmode[i] == NM_SELECTED) tc.pmode[i] = NM_NORMAL;
            }
        }
        else {
            BinaryTree* t = viewTree();
            tc.layoutTree(t->getRoot());
            if (def.type == LT_AVL_BADGES || def.type == LT_AVL_SINGLE || def.type == LT_AVL_DOUBLE || def.type == LT_AVL_PREDICT) {
                for (int i = 0; i < tc.count; i++) {
                    TreeNode* nd = avl.findById(avl.getRoot(), tc.coords[i].id);
                    if (nd) {
                        char b[10];
                        b[0] = '\0';
                        appendStr(b, 10, "bf=");
                        appendInt(b, 10, avl.balanceFactor(nd), true);
                        tc.setBadge(nd->id, b);
                    }
                }
            }
            else if (def.type == LT_AVL_KTH) {
                for (int i = 0; i < tc.count; i++) {
                    TreeNode* nd = avl.findById(avl.getRoot(), tc.coords[i].id);
                    if (nd) {
                        char b[10];
                        b[0] = '\0';
                        appendStr(b, 10, "s=");
                        appendInt(b, 10, nd->size);
                        tc.setBadge(nd->id, b);
                    }
                }
            }
        }
        tc.update(dt);
    }

    // ------------------------------------------------------------------ drawing
    void drawCellRow(sf::RenderWindow& w, const char* label, const int* v, int n, float y, int lo, int hi, int mark, bool dimOutside, bool useDone) {
        stripCell = 62.0f;
        stripX0 = WIN_W / 2.0f - stripCell * n / 2.0f;
        rd.text(w, label, 12, 16, y + 14, PAL_DIM);
        for (int i = 0; i < n; i++) {
            bool inRange = i >= lo && i <= hi;
            sf::Color fill = sf::Color(70, 35, 100);
            sf::Color out = sf::Color(230, 180, 255);
            if (useDone && placed[i]) { fill = modeFill(NM_OK); out = PAL_GREEN; }
            else if (dimOutside && !inRange) { fill = sf::Color(40, 30, 52); out = PAL_GREY; }
            else if (dimOutside && inRange) out = PAL_GOLD;
            if (i == mark) { out = PAL_GOLD; fill = modeFill(NM_SELECTED); }

            rd.rect(w, stripX0 + i * stripCell + 1, y, stripCell - 4, 42, fill, out, 2.0f);
            char b[16];
            b[0] = '\0';
            appendInt(b, 16, v[i]);
            rd.text(w, b, 18, stripX0 + i * stripCell + stripCell / 2.0f - 1, y + 20, PAL_TEXT, true);
        }
    }

    void draw(sf::RenderWindow& w) {
        w.clear(PAL_BG);
        bg.draw(w, WIN_W, WIN_H);
        char buf[220];

        buf[0] = '\0';
        appendStr(buf, 220, "ACT ");
        appendInt(buf, 220, def.act);
        appendStr(buf, 220, " - LEVEL ");
        appendStr(buf, 220, def.id);
        appendStr(buf, 220, " : ");
        appendStr(buf, 220, def.title);
        rd.text(w, buf, 24, WIN_W / 2.0f, 24, PAL_TITLE, true);

        // HUD
        rd.meter(w, 20, 52, 380, 28, score.getAlarm(), score.getCapacity());

        buf[0] = '\0';
        appendStr(buf, 220, "Steps ");
        appendInt(buf, 220, score.getSteps());
        appendStr(buf, 220, " / optimal ");
        appendInt(buf, 220, score.getOptimal());
        appendStr(buf, 220, "   Penalties ");
        appendInt(buf, 220, score.getPenaltyCount());
        appendStr(buf, 220, "   Score ");
        appendInt(buf, 220, score.getScore());
        appendStr(buf, 220, "   Hints ");
        appendInt(buf, 220, score.getHints());
        rd.text(w, buf, 15, 415, 56, PAL_TEXT);
        rd.text(w, objective, 15, 20, 82, PAL_TEXT);

        tc.draw(w);
        sf::Vector2i mp = sf::Mouse::getPosition(w);
        drawStrip(w);

        rd.drawLog(w, log, anim.getPlayhead(), 20, 578, 640, 130, 5);
        rd.panel(w, 676, 578, 624, 130, "BRIEFING / MESSAGES");
        char lines[5][112];
        int nl = rd.wrap(def.brief, 78, lines, 4);
        for (int i = 0; i < nl; i++) rd.text(w, lines[i], 14, 688, 600 + i * 17, PAL_TEXT);
        if (msgTimer > 0.0f) rd.text(w, msg, 14, 688, 674, PAL_TEXT);

        buf[0] = '\0';
        appendStr(buf, 220, "[Z]Undo [H]Hint [P]Replay [Space]Pause [,/.]Step [-/=]Speed x");
        appendFloat1(buf, 220, anim.getSpeed());
        appendStr(buf, 220, " [Tab]Fit [F5]Reset [Esc]Map  Wheel/drag: zoom/pan");
        rd.text(w, buf, 12, 20, 705, PAL_DIM);

        tc.drawTooltip(w, mp, def.act == 4 ? nullptr : viewTree());
        if (flashRed > 0.0f && state == 0)
            rd.rect(w, 0, 0, WIN_W, WIN_H, sf::Color(220, 40, 40, (unsigned char)(flashRed * 70.0f)), sf::Color(0, 0, 0, 0), 0);
        if (state != 0) drawResult(w);
        if (tutorial) drawTutorial(w);
    }

    void drawStrip(sf::RenderWindow& w) {
        char b[200];
        b[0] = '\0';

        if (def.act == 4) {
            int n = heap.getArrayLen();
            int modes[64];
            for (int i = 0; i < n && i < 64; i++) modes[i] = tc.effMode(i);
            rd.drawArray(w, heap.getData(), n, heap.getHeapSize(), WIN_W / 2.0f, 512, modes);

            appendStr(b, 200, "Heap size ");
            appendInt(b, 200, heap.getHeapSize());
            appendStr(b, 200, " | comparisons ");
            appendLong(b, 200, heap.getComparisons());
            appendStr(b, 200, " | swaps ");
            appendLong(b, 200, heap.getSwaps());
            appendStr(b, 200, " | property: ");
            appendStr(b, 200, heap.isMaxHeap() ? "VALID" : "VIOLATED");

            rd.text(w, b, 13, 20, 492, heap.isMaxHeap() ? PAL_GREEN : PAL_RED);
            rd.text(w, "[Click 2 cells] swap  [E]xtract  [B]uild  [F]=heapify root", 13, 20, 478, PAL_DIM);
            return;
        }
        if (def.type == LT_RECONSTRUCT) {
            int top = spTop > 0 ? spTop - 1 : -1;
            int lo = top >= 0 ? spLo[top] : -1, hi = top >= 0 ? spHi[top] : -1;
            int markPre = top >= 0 ? spStart[top] : -1;
            drawCellRow(w, "PREORDER", pre, nArr, stripPreY, -1, -1, markPre, false, false);
            drawCellRow(w, "INORDER (click)", inord, nArr, stripInY, lo, hi, -1, true, true);
            return;
        }
        if (def.type == LT_HEIGHTS || def.type == LT_LCA) {
            bool inputPhase = (def.type == LT_HEIGHTS) || phase == 1;
            if (inputPhase) {
                rd.text(w, "Your answer:", 18, 480, 520, PAL_TEXT);
                rd.rect(w, 610, 508, 90, 34, sf::Color(20, 12, 30), PAL_GOLD, 2.0f);
                if (numLen == 0) {
                    pureCopyStr(b, 200, "_");
                }
                else {
                    appendInt(b, 200, numBuf);
                }
                rd.text(w, b, 20, 655, 525, PAL_TEXT, true);
                rd.text(w, "[0-9] type  [Backspace] erase  [Enter] submit", 13, 720, 520, PAL_DIM);
            }
            else {
                rd.text(w, "Click the room where the two gold routes meet.", 18, 480, 520, PAL_TEXT);
            }
            return;
        }

        switch (def.type) {
        case LT_TRAVERSAL:
            appendStr(b, 200, "Round ");
            appendInt(b, 200, round + 1 > 4 ? 4 : round + 1);
            appendStr(b, 200, "/4 - ");
            appendStr(b, 200, travName(round));
            appendStr(b, 200, " - rooms clicked ");
            appendInt(b, 200, seqPos);
            appendStr(b, 200, " / ");
            appendInt(b, 200, seqLen);
            break;

        case LT_MIRROR:
            appendStr(b, 200, "Tree matches mirror: ");
            appendStr(b, 200, BinaryTree::isSameTree(gen.getRoot(), expected.getRoot()) ? "YES" : "no");
            appendStr(b, 200, "   (A = auto mirror, counts as hint)");
            break;

        case LT_BST_SEARCH:
        case LT_BST_BOSS:
            appendStr(b, 200, "Target key: ");
            appendInt(b, 200, tKey);
            appendStr(b, 200, "    Current room: ");
            appendInt(b, 200, cur ? cur->value : -1);
            appendStr(b, 200, "    [LEFT/A] or [RIGHT/D]");
            break;

        case LT_BST_INSERT:
            appendStr(b, 200, "Insert key: ");
            appendInt(b, 200, tKey);
            appendStr(b, 200, "    Current room: ");
            appendInt(b, 200, cur ? cur->value : -1);
            appendStr(b, 200, "    [LEFT/A] or [RIGHT/D]");
            break;

        case LT_BST_DELETE:
            appendStr(b, 200, "Round ");
            appendInt(b, 200, round + 1);
            appendStr(b, 200, "/3: remove room ");
            appendInt(b, 200, tKey);
            appendStr(b, 200, ".   [1] leaf   [2] one child   [3] two children");
            break;

        case LT_BST_RANGE:
            appendStr(b, 200, "Range [");
            appendInt(b, 200, def.p1);
            appendStr(b, 200, ", ");
            appendInt(b, 200, def.p2);
            appendStr(b, 200, "]: found ");
            appendInt(b, 200, rangeFound);
            appendStr(b, 200, " / ");
            appendInt(b, 200, rangeTotal);
            appendStr(b, 200, " rooms (click them)");
            break;

        case LT_AVL_BADGES:
            appendStr(b, 200, "Unbalanced rooms found: ");
            appendInt(b, 200, rangeFound);
            appendStr(b, 200, " / ");
            appendInt(b, 200, rangeTotal);
            appendStr(b, 200, "   (badge shows balance factor bf)");
            break;

        case LT_AVL_SINGLE:
            appendStr(b, 200, "Vault ");
            appendInt(b, 200, round + 1);
            appendStr(b, 200, "/");
            appendInt(b, 200, rounds);
            appendStr(b, 200, ". Select pivot, then [L] rotate left or [R] rotate right. Wrong: +2 alarm, -50 pts");
            break;

        case LT_AVL_DOUBLE:
            if (phase == 0) {
                appendStr(b, 200, "Vault ");
                appendInt(b, 200, round + 1);
                appendStr(b, 200, "/");
                appendInt(b, 200, rounds);
                appendStr(b, 200, ". Identify the case: [1]LL [2]RR [3]LR [4]RL");
            }
            else {
                appendStr(b, 200, "Vault ");
                appendInt(b, 200, round + 1);
                appendStr(b, 200, "/");
                appendInt(b, 200, rounds);
                appendStr(b, 200, ". Rotation ");
                appendInt(b, 200, rotStep + 1);
                appendStr(b, 200, " of 2: select a pivot, then [L]/[R]");
            }
            break;

        case LT_AVL_PREDICT:
            if (insIdx < insN) {
                appendStr(b, 200, "Insert ");
                appendInt(b, 200, insIdx + 1);
                appendStr(b, 200, "/");
                appendInt(b, 200, insN);
                appendStr(b, 200, ": key ");
                appendInt(b, 200, insSeq[insIdx]);
                appendStr(b, 200, " next.  Predict: [0]none [1]LL [2]RR [3]LR [4]RL");
            }
            else {
                pureCopyStr(b, 200, "All inserts done.");
            }
            break;

        case LT_AVL_KTH:
            appendStr(b, 200, "Looking for the ");
            appendInt(b, 200, def.p1);
            appendStr(b, 200, "-th most valuable. Current subtree k = ");
            appendInt(b, 200, kk);
            appendStr(b, 200, ".  [LEFT] [RIGHT] [ENTER=steal]  (badge s = subtree size)");
            break;

        default:
            b[0] = '\0';
            break;
        }
        rd.text(w, b, 16, 20, 500, PAL_TEXT);
        if (def.type == LT_BST_BOSS) {
            rd.text(w, "The alarm capacity shrinks over time - hurry!", 15, 20, 530, PAL_RED);
        }
    }

    // Smooth-ish up and down value between -1 and 1; repeats every 1.0 of t (a simple triangle wave)
    float wave(float t) {
        float x = t - (float)((int)t);
        if (x < 0.0f) x += 1.0f;
        return x < 0.5f ? x * 4.0f - 1.0f : 3.0f - x * 4.0f;
    }

    // Short explanation card shown the first time a player opens the first level of an act.
    void drawTutorial(sf::RenderWindow& w) {
        const char* title = "";
        const char* L[8];
        int n = 0;
        if (def.act == 1) {
            title = "ACT 1 - THE BREACH: BINARY TREES";
            L[n++] = "A binary tree node has at most two children: LEFT and RIGHT.";
            L[n++] = "Traversals visit every node in a fixed order:";
            L[n++] = "    Preorder: root, left, right      Inorder: left, root, right";
            L[n++] = "    Postorder: left, right, root     Level-order: row by row (uses a queue)";
            L[n++] = "Height of a node = 1 + max(height of left, height of right); empty = 0.";
        }
        else if (def.act == 2) {
            title = "ACT 2 - THE CORRIDOR: BINARY SEARCH TREES";
            L[n++] = "BST rule: keys in the LEFT subtree are smaller, keys in the RIGHT subtree are larger.";
            L[n++] = "Search and insert: compare with the current room, then go left or right.";
            L[n++] = "An inorder walk of a BST lists the keys in sorted order.";
            L[n++] = "Cost is O(h), where h is the height of the tree.";
            L[n++] = "Sorted input builds a tall corridor (h = n) - the worst case.";
        }
        else if (def.act == 3) {
            title = "ACT 3 - THE SELF-BALANCING VAULT: AVL TREES";
            L[n++] = "Balance factor = height(left) - height(right).";
            L[n++] = "An AVL tree keeps every balance factor at -1, 0 or +1.";
            L[n++] = "Left-Left: rotate RIGHT.      Right-Right: rotate LEFT.";
            L[n++] = "Left-Right: rotate left then right.   Right-Left: rotate right then left.";
            L[n++] = "Balanced height keeps search, insert and delete at O(log n).";
        }
        else {
            title = "ACT 4 - THE CORE: MAX HEAP AND HEAP SORT";
            L[n++] = "Max heap: every parent is greater than or equal to its children.";
            L[n++] = "Stored in an array: the children of index i are 2i+1 and 2i+2.";
            L[n++] = "Sift down: swap a node with its LARGER child until it fits.";
            L[n++] = "Extract max: swap root with the last item, shrink the heap, sift down.";
            L[n++] = "Repeating extract max sorts the array: heap sort, O(n log n).";
        }
        float cx = WIN_W / 2.0f, cy = WIN_H / 2.0f;
        rd.rect(w, 0, 0, WIN_W, WIN_H, sf::Color(10, 5, 20, 200), sf::Color(0, 0, 0, 0), 0);
        rd.rect(w, cx - 400, cy - 190, 800, 380, sf::Color(38, 24, 58), PAL_GOLD, 4.0f);
        rd.text(w, title, 26, cx, cy - 155, PAL_TITLE, true);
        for (int i = 0; i < n; i++) rd.text(w, L[i], 17, cx - 370, cy - 100 + i * 32.0f, PAL_TEXT);
        rd.text(w, "Helpful keys:  [H] hint   [Z] undo   [Space] pause animation   [ESC] map", 15, cx, cy + 105, PAL_DIM, true);
        rd.text(w, "Press any key to start", 20, cx, cy + 150, PAL_GREEN, true);
    }

    void drawResult(sf::RenderWindow& w) {
        bool won = state == 1;
        float cx = WIN_W / 2.0f, y = (WIN_H - 330) / 2.0f;
        sf::Color edge = won ? PAL_GREEN : PAL_RED;

        // dim the level
        rd.rect(w, 0, 0, WIN_W, WIN_H, sf::Color(10, 5, 20, 190), sf::Color(0, 0, 0, 0), 0);

        // confetti (only on a win, only when animations are enabled)
        if (won && animOn) {
            const sf::Color conf[5] = { PAL_GOLD, PAL_GREEN, PAL_BLUE, PAL_RED, PAL_TEXT };
            for (int i = 0; i < 70; i++) {
                float fx = (float)((i * 173 + 37) % (int)WIN_W);
                float spd = 90.0f + (float)((i * 37) % 120);
                float ph = (float)((i * 53) % 700);
                float fall = resultTimer * spd + ph;                       // distance fallen
                float lap = WIN_H + 40.0f;
                float fy = fall - lap * (float)((int)(fall / lap)) - 20.0f; // wraps back to the top
                float sway = wave(resultTimer * 0.32f + i * 0.16f) * 12.0f;
                rd.rect(w, fx + sway, fy, 7, 11, conf[i % 5], sf::Color(0, 0, 0, 0), 0);
            }
        }

        // card pops in
        float t = animOn ? resultTimer / 0.35f : 1.0f;
        if (t > 1.0f) t = 1.0f;
        float e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        float cw = 640.0f * e, ch = 330.0f * e;
        rd.rect(w, cx - cw / 2.0f, WIN_H / 2.0f - ch / 2.0f, cw, ch, sf::Color(38, 24, 58), edge, 4.0f);
        if (t < 1.0f) return;

        float pulse = animOn ? wave(resultTimer * 0.64f) * 2.0f : 0.0f;
        bool lastLevel = levelIndex + 1 >= TOTAL_LEVELS;
        if (won) {
            rd.text(w, lastLevel ? "YOU CRACKED EVERY VAULT!" : "CONGRATULATIONS!", (unsigned)(34 + (int)pulse), cx, y + 36, PAL_GREEN, true);
        }
        else {
            rd.text(w, "ALARM FULL - YOU WERE CAUGHT", 28, cx, y + 36, PAL_RED, true);
        }

        char b[160];
        b[0] = '\0';
        if (won) {
            appendStr(b, 160, "VAULT CRACKED!  Level ");
            appendStr(b, 160, def.id);
            appendStr(b, 160, " complete");
        }
        else {
            appendStr(b, 160, "Level ");
            appendStr(b, 160, def.id);
            appendStr(b, 160, " failed - try again");
        }
        rd.text(w, b, 18, cx, y + 72, PAL_TEXT, true);

        if (won) {
            int s = score.getStars();
            int shown = s;
            if (animOn) {
                shown = resultTimer < 0.45f ? 0 : (int)((resultTimer - 0.45f) / 0.4f) + 1;
                if (shown > s) shown = s;
            }
            b[0] = '\0';
            appendChar(b, 160, '[');
            appendChar(b, 160, shown >= 1 ? '*' : ' ');
            appendStr(b, 160, "][");
            appendChar(b, 160, shown >= 2 ? '*' : ' ');
            appendStr(b, 160, "][");
            appendChar(b, 160, shown >= 3 ? '*' : ' ');
            appendStr(b, 160, "]  ");
            appendInt(b, 160, shown);
            appendStr(b, 160, shown == 1 ? " star" : " stars");
            rd.text(w, b, 26, cx, y + 112, PAL_TEXT, true);
        }

        b[0] = '\0';
        appendStr(b, 160, "Steps ");
        appendInt(b, 160, score.getSteps());
        appendStr(b, 160, " (optimal ");
        appendInt(b, 160, score.getOptimal());
        appendStr(b, 160, ")   Penalties ");
        appendInt(b, 160, score.getPenaltyCount());
        appendStr(b, 160, "   Alarm ");
        appendInt(b, 160, score.getAlarm());
        appendStr(b, 160, "/");
        appendInt(b, 160, score.getCapacity());
        rd.text(w, b, 16, cx, y + 152, PAL_TEXT, true);

        b[0] = '\0';
        appendStr(b, 160, "Score ");
        appendInt(b, 160, score.getScore());
        rd.text(w, b, 22, cx, y + 184, PAL_TEXT, true);

        if (def.type == LT_BST_BOSS) {
            rd.text(w, "A sorted delivery built a corridor of height n: searches cost O(n). Balancing keeps height O(log n).", 13, cx, y + 222, PAL_TEXT, true);
        }
        if (won && def.act == 4 && heap.isFullySorted()) {
            rd.text(w, "ACHIEVEMENT: \"Final Vault Unlocked\"", 18, cx, y + 222, PAL_TEXT, true);
            int n = heap.getArrayLen();
            char sa[200];
            sa[0] = '\0';
            appendStr(sa, 200, "Sorted: ");
            for (int i = 0; i < n; i++) {
                appendInt(sa, 200, heap.getData()[i]);
                appendChar(sa, 200, ' ');
            }
            rd.text(w, sa, 15, cx, y + 250, PAL_GREEN, true);
        }
        rd.text(w, won ? "[ENTER] Next level   [R] Retry   [ESC] Campaign map" : "[R] Retry   [ESC] Campaign map", 16, cx, y + 296, PAL_DIM, true);
    }
};

#endif