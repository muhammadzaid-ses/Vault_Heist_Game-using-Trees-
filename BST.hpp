
#ifndef BST_HPP
#define BST_HPP

#include "BinaryTree.hpp"

class BST : public BinaryTree {
protected:
    long comparisons;

    TreeNode* makeNode(int key) {
        return new TreeNode(key, key);
    }

    TreeNode* minNode(TreeNode* node) const {
        TreeNode* current = node;
        while (current && current->left != nullptr)
            current = current->left;
        return current;
    }

    TreeNode* removeRec(TreeNode* node, int key, bool& success) {
        if (!node) {
            success = false;
            return nullptr;
        }

        emit(EV_VISIT, node->id);

        if (key < node->value) {
            comparisons++;
            emit(EV_COMPARE, node->id, key, -1);
            node->left = removeRec(node->left, key, success);
        }
        else if (key > node->value) {
            comparisons++;
            emit(EV_COMPARE, node->id, key, 1);
            node->right = removeRec(node->right, key, success);
        }
        else {
            comparisons++;
            emit(EV_COMPARE, node->id, key, 0);
            success = true;

            if (!node->left || !node->right) {
                TreeNode* temp = node->left ? node->left : node->right;
                int side = (node->parent && node->parent->right == node) ? 1 : 0;

                emit(EV_UNLINK, node->id, node->parent ? node->parent->id : -1, side);

                if (temp)
                    temp->parent = node->parent;

                delete node;
                return temp;
            }

            TreeNode* successor = minNode(node->right);

            emit(EV_SWAP_VALUE, node->id, successor->id);

            node->value = successor->value;
            node->id = successor->id;

            bool ok2 = false;
            node->right = removeRec(node->right, successor->value, ok2);
        }

        return node;
    }

    void rangeRec(TreeNode* nd, int lo, int hi, int* out, int& n, int& visited) const {
        if (!nd)
            return;

        visited++;

        if (nd->value > lo)
            rangeRec(nd->left, lo, hi, out, n, visited);
        else if (nd->left)
            emit(EV_HIGHLIGHT_SUBTREE, nd->left->id, HL_SKIPPED);

        if (nd->value >= lo && nd->value <= hi) {
            out[n++] = nd->value;
            emit(EV_HIGHLIGHT_SUBTREE, nd->id, HL_RESULT);
        }
        else {
            emit(EV_HIGHLIGHT_SUBTREE, nd->id, HL_VISITED);
        }

        if (nd->value < hi)
            rangeRec(nd->right, lo, hi, out, n, visited);
        else if (nd->right)
            emit(EV_HIGHLIGHT_SUBTREE, nd->right->id, HL_SKIPPED);
    }

    bool kthRec(TreeNode* n, int k, int& counter, int& result) const {
        if (!n)
            return false;

        if (kthRec(n->left, k, counter, result))
            return true;

        counter++;

        if (counter == k) {
            result = n->value;
            return true;
        }

        return kthRec(n->right, k, counter, result);
    }

public:
    BST() : BinaryTree(), comparisons(0) {}

    long getComparisons() const {
        return comparisons;
    }

    void resetComparisons() {
        comparisons = 0;
    }

    TreeNode* findNode(int key) const {
        TreeNode* c = root;

        while (c) {
            if (key == c->value)
                return c;

            c = key < c->value ? c->left : c->right;
        }

        return nullptr;
    }

    virtual bool insert(int key) {
        if (!root) {
            root = makeNode(key);
            emit(EV_INSERT, key, -1, 0);
            return true;
        }

        TreeNode* cur = root;

        while (true) {
            emit(EV_VISIT, cur->id);
            comparisons++;

            if (key == cur->value) {
                emit(EV_COMPARE, cur->id, key, 0);
                return false;
            }

            if (key < cur->value) {
                emit(EV_COMPARE, cur->id, key, -1);

                if (!cur->left) {
                    cur->left = makeNode(key);
                    cur->left->parent = cur;

                    emit(EV_INSERT, key, cur->id, 0);
                    return true;
                }

                cur = cur->left;
            }
            else {
                emit(EV_COMPARE, cur->id, key, 1);

                if (!cur->right) {
                    cur->right = makeNode(key);
                    cur->right->parent = cur;

                    emit(EV_INSERT, key, cur->id, 1);
                    return true;
                }

                cur = cur->right;
            }
        }
    }

    TreeNode* search(int key) {
        TreeNode* current = root;

        while (current != nullptr) {
            emit(EV_VISIT, current->id);
            comparisons++;

            if (key == current->value) {
                emit(EV_COMPARE, current->id, key, 0);
                return current;
            }

            if (key < current->value) {
                emit(EV_COMPARE, current->id, key, -1);
                current = current->left;
            }
            else {
                emit(EV_COMPARE, current->id, key, 1);
                current = current->right;
            }
        }

        return nullptr;
    }

    int deleteCase(int key) const {
        TreeNode* n = findNode(key);

        if (!n)
            return 0;

        if (!n->left && !n->right)
            return 1;

        if (!n->left || !n->right)
            return 2;

        return 3;
    }

    virtual bool remove(int key) {
        bool success = false;

        root = removeRec(root, key, success);

        if (root)
            root->parent = nullptr;

        return success;
    }

    TreeNode* findMin() const {
        return minNode(root);
    }

    TreeNode* findMax() const {
        TreeNode* c = root;

        while (c && c->right)
            c = c->right;

        return c;
    }

    TreeNode* successor(int key) const {
        TreeNode* cur = root;
        TreeNode* best = nullptr;

        while (cur) {
            if (key < cur->value) {
                best = cur;
                cur = cur->left;
            }
            else {
                cur = cur->right;
            }
        }

        return best;
    }

    TreeNode* predecessor(int key) const {
        TreeNode* cur = root;
        TreeNode* best = nullptr;

        while (cur) {
            if (key > cur->value) {
                best = cur;
                cur = cur->right;
            }
            else {
                cur = cur->left;
            }
        }

        return best;
    }

    void rangeQuery(int lo, int hi, int* out, int& count, int& visited) const {
        count = 0;
        visited = 0;

        rangeRec(root, lo, hi, out, count, visited);
    }

    int kthSmallest(int k) const {
        int counter = 0;
        int result = -1;

        kthRec(root, k, counter, result);

        return result;
    }

    TreeNode* lcaBST(int a, int b) const {
        TreeNode* cur = root;

        while (cur) {
            if (a < cur->value && b < cur->value)
                cur = cur->left;
            else if (a > cur->value && b > cur->value)
                cur = cur->right;
            else
                return cur;
        }

        return nullptr;
    }
};

#endif
