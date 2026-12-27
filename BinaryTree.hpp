#ifndef BINARY_TREE_HPP
#define BINARY_TREE_HPP

#include <iostream>
#include "Queue.hpp"
#include "EventLog.hpp"

struct TreeNode {
    int id;
    int value;
    TreeNode* left;
    TreeNode* right;
    TreeNode* parent;
    int height;
    int size;

    TreeNode(int identifier, int val) {
        id = identifier;
        value = val;
        left = nullptr;
        right = nullptr;
        parent = nullptr;
        height = 1;
        size = 1;
    }
};

class BinaryTree {
protected:
    TreeNode* root;
    int nextId;
    EventLog* log; // nullptr => events disabled (benchmarks)

    void emit(int t, int a = 0, int b = 0, int c = 0, int d = 0) const {
        if (log) log->add(t, a, b, c, d);
    }

    void clearTree(TreeNode* node) {
        if (!node) return;
        clearTree(node->left);
        clearTree(node->right);
        delete node;
    }

    void preorderHelper(TreeNode* node, int* arr, int& index) const {
        if (!node) return;
        arr[index++] = node->id;
        preorderHelper(node->left, arr, index);
        preorderHelper(node->right, arr, index);
    }

    void inorderHelper(TreeNode* node, int* arr, int& index) const {
        if (!node) return;
        inorderHelper(node->left, arr, index);
        arr[index++] = node->id;
        inorderHelper(node->right, arr, index);
    }

    void postorderHelper(TreeNode* node, int* arr, int& index) const {
        if (!node) return;
        postorderHelper(node->left, arr, index);
        postorderHelper(node->right, arr, index);
        arr[index++] = node->id;
    }

    TreeNode* newNode(int v) {
        TreeNode* n = new TreeNode(nextId++, v);
        return n;
    }

    TreeNode* buildPreIn(const int* pre, int& pi, const int* in, int lo, int hi) {
        if (lo > hi) return nullptr;
        int v = pre[pi++];
        int k = lo;
        while (k <= hi && in[k] != v) k++;
        if (k > hi) return nullptr; // inconsistent input
        TreeNode* nd = newNode(v);
        nd->left = buildPreIn(pre, pi, in, lo, k - 1);
        nd->right = buildPreIn(pre, pi, in, k + 1, hi);
        if (nd->left) nd->left->parent = nd;
        if (nd->right) nd->right->parent = nd;
        return nd;
    }

    TreeNode* buildPostIn(const int* post, int& pi, const int* in, int lo, int hi) {
        if (lo > hi) return nullptr;
        int v = post[pi--];
        int k = lo;
        while (k <= hi && in[k] != v) k++;
        if (k > hi) return nullptr;
        TreeNode* nd = newNode(v);
        nd->right = buildPostIn(post, pi, in, k + 1, hi);
        nd->left = buildPostIn(post, pi, in, lo, k - 1);
        if (nd->left) nd->left->parent = nd;
        if (nd->right) nd->right->parent = nd;
        return nd;
    }

    int diameterHelper(TreeNode* n, int& best) const {
        if (!n) return 0;
        int l = diameterHelper(n->left, best);
        int r = diameterHelper(n->right, best);
        if (l + r > best) best = l + r;
        return (l > r ? l : r) + 1;
    }

    TreeNode* lcaHelper(TreeNode* n, int a, int b) const {
        if (!n) return nullptr;
        if (n->id == a || n->id == b) return n;
        TreeNode* l = lcaHelper(n->left, a, b);
        TreeNode* r = lcaHelper(n->right, a, b);
        if (l && r) return n;
        return l ? l : r;
    }

    bool pathHelper(TreeNode* n, int id, int* out, int& len) const {
        if (!n) return false;
        out[len++] = n->id;
        if (n->id == id) return true;
        if (pathHelper(n->left, id, out, len) || pathHelper(n->right, id, out, len)) return true;
        len--;
        return false;
    }

    static bool symHelper(TreeNode* a, TreeNode* b) {
        if (!a && !b) return true;
        if (!a || !b) return false;
        return a->value == b->value && symHelper(a->left, b->right) && symHelper(a->right, b->left);
    }

    void serializeHelper(TreeNode* n, char* buf, int cap, int& pos) const {
        if (pos >= cap - 16) return;
        if (!n) { buf[pos++] = '#'; buf[pos++] = ' '; return; }
        appendInt(buf, cap, pos, n->value);
        appendStr(buf, cap, pos, " ");
        serializeHelper(n->left, buf, cap, pos);
        serializeHelper(n->right, buf, cap, pos);
    }

    TreeNode* parseHelper(const char*& p, TreeNode* parent, bool idFromValue, bool& bad) {
        while (*p == ' ') p++;
        if (*p == '\0') { bad = true; return nullptr; }
        if (*p == '#') { p++; return nullptr; }
        bool neg = false;
        if (*p == '-') { neg = true; p++; }
        if (!(*p >= '0' && *p <= '9')) { bad = true; return nullptr; }
        long v = 0;
        while (*p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); p++; if (v > 1000000000L) { bad = true; return nullptr; } }
        int val = (int)(neg ? -v : v);
        TreeNode* nd = new TreeNode(idFromValue ? val : nextId++, val);
        nd->parent = parent;
        nd->left = parseHelper(p, nd, idFromValue, bad);
        nd->right = parseHelper(p, nd, idFromValue, bad);
        return nd;
    }

public:
    BinaryTree() : root(nullptr), nextId(1), log(nullptr) {}
    virtual ~BinaryTree() { clearTree(root); }
    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    void setLog(EventLog* l) { log = l; }
    TreeNode* getRoot() const { return root; }

    void setRoot(TreeNode* r) {
        if (r != root) clearTree(root);
        root = r;
    }
    void clear() { clearTree(root); root = nullptr; nextId = 1; }

    int countNodes(TreeNode* node) const {
        if (!node) return 0;
        return 1 + countNodes(node->left) + countNodes(node->right);
    }
    int size() const { return countNodes(root); }

    int height(TreeNode* node) const {
        if (!node) return 0;
        int lh = height(node->left);
        int rh = height(node->right);
        return (lh > rh ? lh : rh) + 1;
    }

    // ---- Recursive traversals (return node ids) ----
    void preorder(int* resultArr, int& sizeOut) const { sizeOut = 0; preorderHelper(root, resultArr, sizeOut); }
    void inorder(int* resultArr, int& sizeOut) const { sizeOut = 0; inorderHelper(root, resultArr, sizeOut); }
    void postorder(int* resultArr, int& sizeOut) const { sizeOut = 0; postorderHelper(root, resultArr, sizeOut); }

    // ---- Iterative traversals ----
    void preorderIter(int* out, int& n) const {
        n = 0;
        if (!root) return;
        TreeNode** st = new TreeNode * [countNodes(root) + 1];
        int top = 0;
        st[top++] = root;
        while (top > 0) {
            TreeNode* x = st[--top];
            out[n++] = x->id;
            if (x->right) st[top++] = x->right;
            if (x->left) st[top++] = x->left;
        }
        delete[] st;
    }

    void inorderIter(int* out, int& n) const {
        n = 0;
        TreeNode** st = new TreeNode * [countNodes(root) + 1];
        int top = 0;
        TreeNode* cur = root;
        while (cur || top > 0) {
            while (cur) { st[top++] = cur; cur = cur->left; }
            cur = st[--top];
            out[n++] = cur->id;
            cur = cur->right;
        }
        delete[] st;
    }

    void postorderIter(int* out, int& n) const {
        n = 0;
        TreeNode** st = new TreeNode * [countNodes(root) + 1];
        int top = 0;
        TreeNode* cur = root;
        TreeNode* last = nullptr;
        while (cur || top > 0) {
            if (cur) { st[top++] = cur; cur = cur->left; }
            else {
                TreeNode* peek = st[top - 1];
                if (peek->right && last != peek->right) cur = peek->right;
                else { out[n++] = peek->id; last = peek; top--; }
            }
        }
        delete[] st;
    }

    void levelOrder(int* out, int& n) const {
        n = 0;
        if (!root) return;
        int cnt = countNodes(root);
        TreeNode** q = new TreeNode * [cnt + 1];
        int head = 0, tail = 0;
        q[tail++] = root;
        while (head < tail) {
            TreeNode* x = q[head++];
            out[n++] = x->id;
            if (x->left) q[tail++] = x->left;
            if (x->right) q[tail++] = x->right;
        }
        delete[] q;
    }

    // ---- Reconstruction (values must be distinct) ----
    void buildFromPreIn(const int* pre, const int* in, int n) {
        clear();
        int pi = 0;
        root = buildPreIn(pre, pi, in, 0, n - 1);
    }
    void buildFromPostIn(const int* post, const int* in, int n) {
        clear();
        int pi = n - 1;
        root = buildPostIn(post, pi, in, 0, n - 1);
    }

    // ---- Queries ----
    int diameter() const { int best = 0; diameterHelper(root, best); return best; }

    TreeNode* findById(TreeNode* n, int id) const {
        if (!n) return nullptr;
        if (n->id == id) return n;
        TreeNode* l = findById(n->left, id);
        return l ? l : findById(n->right, id);
    }

    TreeNode* lca(int idA, int idB) const { return lcaHelper(root, idA, idB); }

    bool pathTo(int id, int* out, int& len) const {
        len = 0;
        return pathHelper(root, id, out, len);
    }

    int depthOf(int id) const {
        int tmp[1024]; int len = 0;
        if (!pathHelper(root, id, tmp, len)) return -1;
        return len - 1;
    }

    // Path length in EDGES between two nodes
    int distance(int idA, int idB) const {
        TreeNode* l = lca(idA, idB);
        if (!l) return -1;
        return depthOf(idA) + depthOf(idB) - 2 * depthOf(l->id);
    }

    static bool isSameTree(TreeNode* a, TreeNode* b) {
        if (!a && !b) return true;
        if (!a || !b) return false;
        return a->value == b->value && isSameTree(a->left, b->left) && isSameTree(a->right, b->right);
    }
    bool isSymmetric() const { return !root || symHelper(root->left, root->right); }

    // ---- Mutations ----
    void mirror() { mirrorHelper(root); }
    void mirrorHelper(TreeNode* node) {
        if (!node) return;
        TreeNode* temp = node->left;
        node->left = node->right;
        node->right = temp;
        mirrorHelper(node->left);
        mirrorHelper(node->right);
    }
    // swap the two children of one node (one manual mirror step)
    void swapChildren(TreeNode* node) {
        if (!node) return;
        TreeNode* t = node->left; node->left = node->right; node->right = t;
    }

    // Attach a new node under 'parent' (nullptr => becomes the root). Returns the new node.
    TreeNode* attach(TreeNode* parent, bool asLeft, int value) {
        TreeNode* nn = newNode(value);
        if (!parent) { clearTree(root); root = nn; return nn; }
        nn->parent = parent;
        if (asLeft) parent->left = nn; else parent->right = nn;
        return nn;
    }

    // General tree growth: first free slot in level order
    TreeNode* insertLevelOrder(int value) {
        TreeNode* nn = newNode(value);
        if (!root) { root = nn; return nn; }
        int cnt = countNodes(root);
        TreeNode** q = new TreeNode * [cnt + 1];
        int head = 0, tail = 0;
        q[tail++] = root;
        while (head < tail) {
            TreeNode* x = q[head++];
            if (!x->left) { x->left = nn; nn->parent = x; break; }
            q[tail++] = x->left;
            if (!x->right) { x->right = nn; nn->parent = x; break; }
            q[tail++] = x->right;
        }
        delete[] q;
        return nn;
    }

    // ---- Cloning / recomputation / serialisation ----
    static TreeNode* cloneTree(TreeNode* n, TreeNode* parent = nullptr) {
        if (!n) return nullptr;
        TreeNode* c = new TreeNode(n->id, n->value);
        c->height = n->height; c->size = n->size; c->parent = parent;
        c->left = cloneTree(n->left, c);
        c->right = cloneTree(n->right, c);
        return c;
    }

    // Recomputes parent links, heights and sizes for a whole subtree
    static int recomputeAll(TreeNode* n, TreeNode* parent) {
        if (!n) return 0;
        n->parent = parent;
        int lh = recomputeAll(n->left, n);
        int rh = recomputeAll(n->right, n);
        n->height = (lh > rh ? lh : rh) + 1;
        n->size = (n->left ? n->left->size : 0) + (n->right ? n->right->size : 0) + 1;
        return n->height;
    }

    // Preorder with null markers, e.g. "50 30 # # 70 60 # # #"
    void serialize(char* buf, int cap) const {
        int pos = 0;
        serializeHelper(root, buf, cap, pos);
        if (pos > 0 && buf[pos - 1] == ' ') pos--;
        buf[pos] = '\0';
    }

    // Returns false (and leaves the tree empty) on malformed text.
    bool deserialize(const char* text, bool idFromValue) {
        clear();
        const char* p = text;
        bool bad = false;
        TreeNode* r = parseHelper(p, nullptr, idFromValue, bad);
        if (bad) { clearTree(r); root = nullptr; return false; }
        root = r;
        recomputeAll(root, nullptr);
        return true;
    }

    int getNextId() const { return nextId; }
};

#endif