#ifndef LAYOUT_ENGINE_HPP
#define LAYOUT_ENGINE_HPP

#include "BinaryTree.hpp"

// Computed 2D coordinates for a node (world units)
struct NodeCoord {
    int id;
    int value;
    float x;
    float y;
    bool hasLeft;
    bool hasRight;
    float leftX;
    float leftY;
    float rightX;
    float rightY;
    int parentId;   // -1 for the root
    int depth;
};

const int MAX_LAYOUT_NODES = 512;

// In-order layout: x follows the in-order rank, y follows depth, so nodes never overlap
// (the old halving-offset layout overlapped on deep trees). Also lays out heap and array cells.
class LayoutEngine {
private:
    float xGap;
    float yGap;

    // returns the slot index used for this node (or -1)
    int place(TreeNode* node, int depth, int parentId, int& rank, float startY,
        NodeCoord* out, int& count, int maxNodes) {
        if (!node || count >= maxNodes) return -1;
        int slot = count++;
        out[slot].id = node->id;
        out[slot].value = node->value;
        out[slot].parentId = parentId;
        out[slot].depth = depth;
        out[slot].y = startY + static_cast<float>(depth) * yGap;
        out[slot].hasLeft = false;
        out[slot].hasRight = false;
        out[slot].leftX = 0.0f;
        out[slot].leftY = 0.0f;
        out[slot].rightX = 0.0f;
        out[slot].rightY = 0.0f;

        int ls = place(node->left, depth + 1, node->id, rank, startY, out, count, maxNodes);
        out[slot].x = static_cast<float>(rank) * xGap;
        rank++;
        int rs = place(node->right, depth + 1, node->id, rank, startY, out, count, maxNodes);

        if (ls >= 0) {
            out[slot].hasLeft = true;
            out[slot].leftY = out[ls].y;
        }
        if (rs >= 0) {
            out[slot].hasRight = true;
            out[slot].rightY = out[rs].y;
        }
        return slot;
    }

public:
    LayoutEngine() : xGap(58.0f), yGap(74.0f) {}

    void setGaps(float xg, float yg) {
        xGap = xg;
        yGap = yg;
    }

    void layoutTree(TreeNode* root, float startX, float startY, NodeCoord* outCoords, int& totalCount, int maxNodes) {
        totalCount = 0;
        int rank = 0;
        place(root, 0, -1, rank, startY, outCoords, totalCount, maxNodes);
        if (totalCount == 0) return;

        float shift = startX - static_cast<float>(rank - 1) * xGap / 2.0f;
        for (int i = 0; i < totalCount; i++) {
            outCoords[i].x += shift;
        }

        // child x positions (needed by the legacy leftX/rightX fields)
        for (int i = 0; i < totalCount; i++) {
            for (int j = 0; j < totalCount; j++) {
                if (outCoords[j].parentId == outCoords[i].id && j != i) {
                    if (outCoords[j].x < outCoords[i].x) {
                        outCoords[i].leftX = outCoords[j].x;
                    }
                    else {
                        outCoords[i].rightX = outCoords[j].x;
                    }
                }
            }
        }
    }

    // Heap as a complete binary tree: id == array index, active elements only
    void layoutHeap(const int* data, int n, float centerX, float topY, float width, float yStep,
        NodeCoord* out, int& count) {
        count = 0;
        for (int i = 0; i < n && i < MAX_LAYOUT_NODES; i++) {
            int level = 0;
            while (((1 << (level + 1)) - 1) <= i) {
                level++;
            }
            int first = (1 << level) - 1;
            int pos = i - first;
            int slots = 1 << level;

            NodeCoord& c = out[count++];
            c.id = i;
            c.value = data[i];
            c.x = centerX - width / 2.0f + (static_cast<float>(pos) + 0.5f) * (width / static_cast<float>(slots));
            c.y = topY + static_cast<float>(level) * yStep;
            c.parentId = (i == 0) ? -1 : (i - 1) / 2;
            c.depth = level;
            c.hasLeft = (2 * i + 1 < n);
            c.hasRight = (2 * i + 2 < n);
            c.leftX = 0.0f;
            c.leftY = 0.0f;
            c.rightX = 0.0f;
            c.rightY = 0.0f;
        }
    }

    // x positions of n array cells starting at startX
    void layoutArray(int n, float startX, float cellW, float* outX) {
        for (int i = 0; i < n; i++) {
            outX[i] = startX + static_cast<float>(i) * cellW;
        }
    }
};

#endif