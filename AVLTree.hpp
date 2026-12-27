#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include "BST.hpp"

class AVLTree : public BST {
private:
    long rotationCount;
    int lastRotations; // rotations performed by the most recent insert/remove

    int getHeight(TreeNode* n) const { return n ? n->height : 0; }

    void updateHeightAndSize(TreeNode* n) {
        if (!n) return;
        int lh = getHeight(n->left);
        int rh = getHeight(n->right);
        int oldH = n->height, oldS = n->size;
        n->height = (lh > rh ? lh : rh) + 1;
        int ls = n->left ? n->left->size : 0;
        int rs = n->right ? n->right->size : 0;
        n->size = ls + rs + 1;
        if (log) {
            if (oldH != n->height) emit(EV_UPDATE_HEIGHT, n->id, oldH, n->height);
            if (oldS != n->size) emit(EV_UPDATE_SIZE, n->id, oldS, n->size);
        }
    }

    TreeNode* rotateRight(TreeNode* y) {
        TreeNode* x = y->left;
        TreeNode* T2 = x->right;
        x->right = y;
        y->left = T2;
        x->parent = y->parent;
        y->parent = x;
        if (T2) T2->parent = y;
        updateHeightAndSize(y);
        updateHeightAndSize(x);
        rotationCount++; lastRotations++;
        return x;
    }

    TreeNode* rotateLeft(TreeNode* x) {
        TreeNode* y = x->right;
        TreeNode* T2 = y->left;
        y->left = x;
        x->right = T2;
        y->parent = x->parent;
        x->parent = y;
        if (T2) T2->parent = x;
        updateHeightAndSize(x);
        updateHeightAndSize(y);
        rotationCount++; lastRotations++;
        return y;
    }

    // Chooses LL, RR, LR or RL. Works for both insertion and deletion.
    TreeNode* rebalance(TreeNode* node) {
        updateHeightAndSize(node);
        int bf = balanceFactor(node);
        if (bf > 1 || bf < -1) emit(EV_BALANCE_ALERT, node->id, bf);
        if (bf > 1) {
            if (balanceFactor(node->left) >= 0) { // LL
                emit(EV_ROTATE, ROT_LL, node->id);
                return rotateRight(node);
            }
            emit(EV_ROTATE, ROT_LR, node->id); // LR
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (bf < -1) {
            if (balanceFactor(node->right) <= 0) { // RR
                emit(EV_ROTATE, ROT_RR, node->id);
                return rotateLeft(node);
            }
            emit(EV_ROTATE, ROT_RL, node->id); // RL
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    TreeNode* insertAVL(TreeNode* node, int key, TreeNode* parentNode, int side, bool& inserted) {
        if (!node) {
            TreeNode* nn = makeNode(key);
            nn->parent = parentNode;
            inserted = true;
            emit(EV_INSERT, key, parentNode ? parentNode->id : -1, side);
            return nn;
        }
        emit(EV_VISIT, node->id);
        comparisons++;
        if (key < node->value) {
            emit(EV_COMPARE, node->id, key, -1);
            node->left = insertAVL(node->left, key, node, 0, inserted);
        }
        else if (key > node->value) {
            emit(EV_COMPARE, node->id, key, 1);
            node->right = insertAVL(node->right, key, node, 1, inserted);
        }
        else {
            emit(EV_COMPARE, node->id, key, 0);
            inserted = false;
            return node;
        }
        if (!inserted) return node;
        return rebalance(node);
    }

    TreeNode* removeAVL(TreeNode* node, int key, bool& ok) {
        if (!node) { ok = false; return nullptr; }
        emit(EV_VISIT, node->id);
        comparisons++;
        if (key < node->value) {
            emit(EV_COMPARE, node->id, key, -1);
            node->left = removeAVL(node->left, key, ok);
        }
        else if (key > node->value) {
            emit(EV_COMPARE, node->id, key, 1);
            node->right = removeAVL(node->right, key, ok);
        }
        else {
            emit(EV_COMPARE, node->id, key, 0);
            ok = true;
            if (!node->left || !node->right) {
                TreeNode* t = node->left ? node->left : node->right;
                int side = (node->parent && node->parent->right == node) ? 1 : 0;
                emit(EV_UNLINK, node->id, node->parent ? node->parent->id : -1, side);
                if (t) t->parent = node->parent;
                delete node;
                return t;
            }
            TreeNode* s = minNode(node->right);
            emit(EV_SWAP_VALUE, node->id, s->id);
            node->value = s->value;
            node->id = s->id;
            bool ok2 = false;
            node->right = removeAVL(node->right, s->value, ok2);
        }
        if (!ok) return node;
        return rebalance(node);
    }

    int rankRec(TreeNode* n, int key) const {
        int r = 0;
        while (n) {
            if (key < n->value) n = n->left;
            else {
                r += (n->left ? n->left->size : 0) + 1;
                n = n->right;
            }
        }
        return r;
    }

    bool balancedRec(TreeNode* n) const {
        if (!n) return true;
        int bf = balanceFactor(n);
        if (bf < -1 || bf > 1) return false;
        return balancedRec(n->left) && balancedRec(n->right);
    }

public:
    AVLTree() : BST(), rotationCount(0), lastRotations(0) {}

    int balanceFactor(TreeNode* n) const { return n ? getHeight(n->left) - getHeight(n->right) : 0; }
    long getRotationCount() const { return rotationCount; }
    int getLastRotations() const { return lastRotations; }
    void resetCounters() { rotationCount = 0; lastRotations = 0; comparisons = 0; }

    bool insert(int key) override {
        bool inserted = false;
        lastRotations = 0;
        root = insertAVL(root, key, nullptr, 0, inserted);
        if (root) root->parent = nullptr;
        return inserted;
    }


    bool remove(int key) override {
        bool ok = false;
        lastRotations = 0;
        root = removeAVL(root, key, ok);
        if (root) root->parent = nullptr;
        return ok;
    }

    // ---- unbalanced editing (levels where the player repairs the tree) ----
    bool insertNoBalance(int key) {
        bool r = BST::insert(key);
        recomputeAll(root, nullptr);
        return r;
    }
    bool removeNoBalance(int key) {
        bool r = BST::remove(key);
        recomputeAll(root, nullptr);
        return r;
    }

    // Manual single rotation around the node holding 'key'. left=true => rotateLeft.
    bool rotateAt(int key, bool left) {
        TreeNode* n = findNode(key);
        if (!n) return false;
        if (left && !n->right) return false;
        if (!left && !n->left) return false;
        TreeNode* p = n->parent;
        TreeNode* top = left ? rotateLeft(n) : rotateRight(n);
        top->parent = p;
        if (!p) root = top;
        else if (p->left == n) p->left = top;
        else p->right = top;
        emit(EV_ROTATE, left ? ROT_RR : ROT_LL, key);
        recomputeAll(root, nullptr);
        return true;
    }

    int requiredRotation(TreeNode* node) const {
        int bf = balanceFactor(node);
        if (bf > 1) return balanceFactor(node->left) >= 0 ? ROT_LL : ROT_LR;
        if (bf < -1) return balanceFactor(node->right) <= 0 ? ROT_RR : ROT_RL;
        return -1;
    }

    // Deepest node (closest to leaves) that violates the AVL condition, or nullptr
    TreeNode* findUnbalanced(TreeNode* n) const {
        if (!n) return nullptr;
        TreeNode* l = findUnbalanced(n->left);
        if (l) return l;
        TreeNode* r = findUnbalanced(n->right);
        if (r) return r;
        int bf = balanceFactor(n);
        return (bf > 1 || bf < -1) ? n : nullptr;
    }

    bool isBalanced() const { return balancedRec(root); }

    // k-th smallest (1-based) in O(log n) using subtree sizes. -1 if out of range.
    int kth(int k) const {
        TreeNode* current = root;
        int currentK = k;
        while (current != nullptr) {
            int leftSize = current->left ? current->left->size : 0;
            if (currentK == leftSize + 1) return current->value;
            else if (currentK <= leftSize) current = current->left;
            else { currentK -= (leftSize + 1); current = current->right; }
        }
        return -1;
    }

    // Number of keys <= key
    int rank(int key) const { return rankRec(root, key); }
    int countInRange(int lo, int hi) const { return rank(hi) - rank(lo - 1); }
};

#endif
