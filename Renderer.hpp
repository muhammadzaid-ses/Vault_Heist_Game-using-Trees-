#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <SFML/Graphics.hpp>
#include "Util.hpp"
#include "EventLog.hpp"
#include "BinaryTree.hpp"
#include "LayoutEngine.hpp"

// ---------- screen geometry ----------
const float WIN_W = 1320.0f;
const float WIN_H = 720.0f;
const float CANVAS_X = 0.0f;
const float CANVAS_Y = 100.0f;
const float CANVAS_W = 1320.0f;
const float CANVAS_H = 370.0f;
const int MAXID = 1024;

// ---------- palette (purple vault theme + status colours) ----------
const sf::Color PAL_BG(30, 20, 45);
const sf::Color PAL_PANEL(44, 30, 66);
const sf::Color PAL_PANEL_EDGE(110, 80, 150);
const sf::Color PAL_TITLE(240, 236, 226);
const sf::Color PAL_TEXT(236, 232, 222);
const sf::Color PAL_DIM(200, 200, 208);
const sf::Color PAL_GREEN(110, 225, 145);
const sf::Color PAL_RED(245, 95, 115);
const sf::Color PAL_YELLOW(245, 215, 90);
const sf::Color PAL_BLUE(105, 175, 255);
const sf::Color PAL_GREY(172, 172, 182);
const sf::Color PAL_GOLD(255, 200, 60);

// ---------- node display modes (colour is never the only signal: each has a text tag) ----------
const int NM_NORMAL = 0;
const int NM_VISITED = 1;   // blue   "V"
const int NM_SELECTED = 2;  // gold   "SEL"
const int NM_OK = 3;        // green  "OK"
const int NM_WRONG = 4;     // red    "X"
const int NM_SKIPPED = 5;   // grey   "skip"
const int NM_WARN = 6;      // yellow "!"
const int NM_TARGET = 7;    // gold   "TARGET"

 sf::Color modeFill(int m) {
    switch (m) {
    case NM_VISITED: return sf::Color(28, 58, 110);
    case NM_SELECTED: return sf::Color(95, 72, 20);
    case NM_OK: return sf::Color(24, 82, 52);
    case NM_WRONG: return sf::Color(105, 26, 42);
    case NM_SKIPPED: return sf::Color(48, 48, 60);
    case NM_WARN: return sf::Color(105, 88, 20);
    case NM_TARGET: return sf::Color(95, 72, 20);
    default: return sf::Color(70, 35, 100);
    }
}
 sf::Color modeOutline(int m) {
    switch (m) {
    case NM_VISITED: return PAL_BLUE;
    case NM_SELECTED: return PAL_GOLD;
    case NM_OK: return PAL_GREEN;
    case NM_WRONG: return PAL_RED;
    case NM_SKIPPED: return PAL_GREY;
    case NM_WARN: return PAL_YELLOW;
    case NM_TARGET: return PAL_GOLD;
    default: return sf::Color(230, 180, 255);
    }
}
 const char* modeTag(int m) {
    switch (m) {
    case NM_VISITED: return "V";
    case NM_SELECTED: return "SEL";
    case NM_OK: return "OK";
    case NM_WRONG: return "X";
    case NM_SKIPPED: return "skip";
    case NM_WARN: return "!";
    case NM_TARGET: return "TARGET";
    default: return "";
    }
}

// ---------- generic drawing helpers ----------
class Renderer {
public:
    sf::Font font;
    bool fontLoaded;
    // geometry of the last drawn array (for hit testing)
    float arrX0, arrY0, arrCell, arrH;
    int arrN;

    Renderer() : fontLoaded(false), arrX0(0), arrY0(0), arrCell(0), arrH(0), arrN(0) {
        const char* paths[] = { "arial.ttf", "data/arial.ttf", "C:/Windows/Fonts/arial.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf" };
        for (int i = 0; i < 6 && !fontLoaded; i++) fontLoaded = font.openFromFile(paths[i]);
    }

    void text(sf::RenderTarget& t, const char* s, unsigned size, float x, float y, sf::Color c, bool center = false) {
        if (!fontLoaded) return;
        sf::Text tx(font, s, size);
        tx.setFillColor(c);
        if (center) {
            sf::FloatRect b = tx.getLocalBounds();
            tx.setOrigin({ b.position.x + b.size.x / 2.0f, b.position.y + b.size.y / 2.0f });
        }
        tx.setPosition({ x, y });
        t.draw(tx);
    }

    void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color outline, float thick = 0.0f) {
        sf::RectangleShape r({ w, h });
        r.setPosition({ x, y });
        r.setFillColor(fill);
        if (thick > 0.0f) { r.setOutlineThickness(thick); r.setOutlineColor(outline); }
        t.draw(r);
    }

    void line(sf::RenderTarget& t, float x1, float y1, float x2, float y2, sf::Color c, float thick = 2.0f) {
        float dx = x2 - x1, dy = y2 - y1;
        float len = sf::Vector2f(dx, dy).length();
        if (len < 0.5f) return;
        sf::RectangleShape r({ len, thick });
        r.setOrigin({ 0.0f, thick / 2.0f });
        r.setPosition({ x1, y1 });
        r.setRotation(sf::Vector2f(dx, dy).angle());
        r.setFillColor(c);
        t.draw(r);
    }

    void panel(sf::RenderTarget& t, float x, float y, float w, float h, const char* title = nullptr) {
        rect(t, x, y, w, h, PAL_PANEL, PAL_PANEL_EDGE, 2.0f);
        if (title) text(t, title, 13, x + 10, y + 5, PAL_DIM);
    }

    // Alarm meter. Text label is always shown (never colour alone).
    void meter(sf::RenderTarget& t, float x, float y, float w, float h, int alarm, int cap) {
        rect(t, x, y, w, h, sf::Color(20, 12, 30), PAL_PANEL_EDGE, 2.0f);
        float ratio = cap > 0 ? (float)alarm / (float)cap : 1.0f;
        if (ratio > 1.0f) ratio = 1.0f;
        sf::Color c = ratio < 0.5f ? PAL_GREEN : (ratio < 0.8f ? PAL_YELLOW : PAL_RED);
        rect(t, x, y, w * ratio, h, c, c, 0.0f);
        char buf[48];
        {
            int bp = 0;
            buf[0] = '\0';
            appendStr(buf, (int)sizeof(buf), bp, "ALARM ");
            appendInt(buf, (int)sizeof(buf), bp, alarm);
            appendStr(buf, (int)sizeof(buf), bp, " / ");
            appendInt(buf, (int)sizeof(buf), bp, cap);
        }
        text(t, buf, 15, x + w / 2.0f, y + h / 2.0f - 1.0f, sf::Color(255, 255, 255), true);
    }

    // Pure C++ string length (replaces strlen)
    static int textLength(const char* s) {
        int len = 0;
        while (s[len] != '\0') len++;
        return len;
    }

    // Word-wrap into fixed-size line buffers. Returns number of lines.
    int wrap(const char* s, int maxChars, char lines[][112], int maxLines) {
        int n = 0, i = 0, len = textLength(s);
        while (i < len && n < maxLines) {
            int end = i + maxChars;
            if (end >= len) end = len;
            else { int j = end; while (j > i && s[j] != ' ') j--; if (j > i) end = j; }
            int k = 0;
            for (int p = i; p < end && k < 111; p++) lines[n][k++] = s[p];
            lines[n][k] = '\0';
            n++;
            i = end;
            while (i < len && s[i] == ' ') i++;
        }
        return n;
    }

    // Array view with labelled ACTIVE HEAP and SORTED regions (colour + text + outline style).
    // mode[] holds one display mode per index (may be null).
    void drawArray(sf::RenderTarget& t, const int* data, int n, int heapSize, float centerX, float y, const int* mode) {
        if (n <= 0) { arrN = 0; return; }
        float cell = n <= 12 ? 62.0f : (n <= 18 ? 48.0f : 34.0f);
        float h = 46.0f;
        float x0 = centerX - cell * n / 2.0f;
        arrX0 = x0; arrY0 = y; arrCell = cell; arrH = h; arrN = n;
        for (int i = 0; i < n; i++) {
            bool sorted = i >= heapSize;
            int m = mode ? mode[i] : NM_NORMAL;
            sf::Color fill = sorted ? sf::Color(22, 70, 48) : sf::Color(70, 35, 100);
            sf::Color out = sorted ? PAL_GREEN : sf::Color(230, 180, 255);
            if (m != NM_NORMAL) { fill = modeFill(m); out = modeOutline(m); }
            rect(t, x0 + i * cell + 1, y, cell - 4, h, fill, out, sorted ? 3.0f : 2.0f);
            char b[16];
            {
                int bp = 0;
                b[0] = '\0';
                appendInt(b, (int)sizeof(b), bp, data[i]);
            }
            text(t, b, cell > 40 ? 18 : 14, x0 + i * cell + (cell - 4) / 2.0f + 1, y + h / 2.0f - 2, PAL_TEXT, true);
            {
                int bp = 0;
                b[0] = '\0';
                appendStr(b, (int)sizeof(b), bp, "[");
                appendInt(b, (int)sizeof(b), bp, i);
                appendStr(b, (int)sizeof(b), bp, "]");
            }
            text(t, b, 11, x0 + i * cell + (cell - 4) / 2.0f + 1, y + h + 10, PAL_DIM, true);
            if (m != NM_NORMAL && modeTag(m)[0]) text(t, modeTag(m), 10, x0 + i * cell + (cell - 4) / 2.0f + 1, y - 8, out, true);
        }
        char lab[64];
        if (heapSize > 0) {
            {
                int bp = 0;
                lab[0] = '\0';
                appendStr(lab, (int)sizeof(lab), bp, "ACTIVE HEAP (size ");
                appendInt(lab, (int)sizeof(lab), bp, heapSize);
                appendStr(lab, (int)sizeof(lab), bp, ")");
            }
            float w = cell * heapSize;
            line(t, x0 + 2, y - 20, x0 + w - 4, y - 20, PAL_TEXT, 2.0f);
            text(t, lab, 12, x0 + w / 2.0f, y - 30, PAL_TEXT, true);
        }
        if (heapSize < n) {
            float w = cell * (n - heapSize);
            float sx = x0 + cell * heapSize;
            line(t, sx + 2, y - 20, sx + w - 4, y - 20, PAL_GREEN, 2.0f);
            text(t, "SORTED REGION", 12, sx + w / 2.0f, y - 30, PAL_GREEN, true);
        }
    }

    // index of the array cell under a point, or -1
    int arrayAt(float mx, float my) const {
        if (arrN <= 0) return -1;
        if (my < arrY0 || my > arrY0 + arrH) return -1;
        float rel = mx - arrX0;
        if (rel < 0) return -1;
        int i = (int)(rel / arrCell);
        return i < arrN ? i : -1;
    }

    // Event log panel + scrubber (playhead out of total)
    void drawLog(sf::RenderTarget& t, const EventLog& log, int playhead, float x, float y, float w, float h, int lines) {
        panel(t, x, y, w, h, "EVENT LOG");
        int total = log.size();
        if (playhead > total) playhead = total;
        int from = playhead - lines;
        if (from < 0) from = 0;
        float ly = y + 24;
        if (playhead == 0) text(t, "(no events yet)", 13, x + 10, ly, PAL_GREY);
        for (int i = from; i < playhead; i++) {
            char buf[120];
            eventToString(log.get(i), buf, sizeof(buf));
            char line2[130];
            {
                int bp = 0;
                line2[0] = '\0';
                int pv = i + 1;
                if (pv < 10) appendStr(line2, (int)sizeof(line2), bp, "  ");
                else if (pv < 100) appendStr(line2, (int)sizeof(line2), bp, " ");
                appendInt(line2, (int)sizeof(line2), bp, pv);
                appendStr(line2, (int)sizeof(line2), bp, "  ");
                appendStr(line2, (int)sizeof(line2), bp, buf);
            }
            text(t, line2, 13, x + 10, ly, i == playhead - 1 ? PAL_TEXT : PAL_DIM);
            ly += 17;
        }
        // scrubber
        float bx = x + 10, by = y + h - 14, bw = w - 20;
        rect(t, bx, by, bw, 6, sf::Color(20, 12, 30), PAL_PANEL_EDGE, 1.0f);
        float p = total > 0 ? (float)playhead / (float)total : 1.0f;
        rect(t, bx, by, bw * p, 6, PAL_BLUE, PAL_BLUE, 0.0f);
        char sc[40];
        {
            int bp = 0;
            sc[0] = '\0';
            appendInt(sc, (int)sizeof(sc), bp, playhead);
            appendStr(sc, (int)sizeof(sc), bp, "/");
            appendInt(sc, (int)sizeof(sc), bp, total);
        }
        text(t, sc, 11, x + w - 55, y + 5, PAL_DIM);
    }

    // Modal result card
    void card(sf::RenderTarget& t, float w, float h, sf::Color edge) {
        rect(t, 0, 0, WIN_W, WIN_H, sf::Color(10, 5, 20, 190), sf::Color(0, 0, 0, 0), 0);
        rect(t, (WIN_W - w) / 2.0f, (WIN_H - h) / 2.0f, w, h, sf::Color(38, 24, 58), edge, 4.0f);
    }
};

// ---------- tree / heap canvas with zoom, pan, fit, tweening and tooltips ----------
class TreeCanvas {
public:
    Renderer* rd;
    LayoutEngine layout;
    NodeCoord coords[MAX_LAYOUT_NODES];
    int count;
    float px[MAXID], py[MAXID];
    bool known[MAXID], seen[MAXID];
    int pmode[MAXID];     // persistent mode
    int tmode[MAXID];     // transient (flash) mode
    float ttl[MAXID];
    char badge[MAXID][10];
    float cx, cy, zoom;
    bool autoFit, dragging;
    sf::Vector2i lastMouse;
    bool heapView;

    TreeCanvas(Renderer* r) : rd(r), count(0), cx(660.0f), cy(100.0f), zoom(1.0f), autoFit(true), dragging(false), lastMouse(0, 0), heapView(false) {
        reset();
    }

    void reset() {
        for (int i = 0; i < MAXID; i++) { pmode[i] = NM_NORMAL; tmode[i] = NM_NORMAL; ttl[i] = 0.0f; badge[i][0] = '\0'; known[i] = false; seen[i] = false; px[i] = py[i] = 0.0f; }
        count = 0; autoFit = true; dragging = false;
    }
    void clearModes() { for (int i = 0; i < MAXID; i++) { pmode[i] = NM_NORMAL; tmode[i] = NM_NORMAL; ttl[i] = 0.0f; } }
    void clearBadges() { for (int i = 0; i < MAXID; i++) badge[i][0] = '\0'; }
    void setMode(int id, int m) { if (id >= 0 && id < MAXID) pmode[id] = m; }
    void flash(int id, int m, float seconds = 0.7f) { if (id >= 0 && id < MAXID) { tmode[id] = m; ttl[id] = seconds; } }
    void setBadge(int id, const char* s) { if (id >= 0 && id < MAXID) copyStr(badge[id], 10, s); }
    int effMode(int id) const { if (id < 0 || id >= MAXID) return NM_NORMAL; return ttl[id] > 0.0f ? tmode[id] : pmode[id]; }

    void layoutTree(TreeNode* root) {
        heapView = false;
        layout.layoutTree(root, 660.0f, 40.0f, coords, count, MAX_LAYOUT_NODES);
    }
    void layoutHeapView(const int* data, int n) {
        heapView = true;
        layout.layoutHeap(data, n, 660.0f, 30.0f, 780.0f, 70.0f, coords, count);
    }

    void update(float dt) {
        for (int i = 0; i < MAXID; i++) {
            if (ttl[i] > 0.0f) { ttl[i] -= dt; if (ttl[i] <= 0.0f) { ttl[i] = 0.0f; tmode[i] = NM_NORMAL; } }
            seen[i] = false;
        }
        float k = dt * 10.0f; if (k > 1.0f) k = 1.0f;
        for (int i = 0; i < count; i++) {
            int id = coords[i].id;
            if (id < 0 || id >= MAXID) continue;
            seen[id] = true;
            if (!known[id]) {
                int p = coords[i].parentId;
                if (p >= 0 && p < MAXID && known[p]) { px[id] = px[p]; py[id] = py[p]; }
                else { px[id] = coords[i].x; py[id] = coords[i].y; }
                known[id] = true;
            }
            px[id] += (coords[i].x - px[id]) * k;
            py[id] += (coords[i].y - py[id]) * k;
        }
        for (int i = 0; i < MAXID; i++) if (!seen[i]) known[i] = false;
        if (autoFit && count > 0) {
            float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
            for (int i = 0; i < count; i++) {
                if (coords[i].x < minX) minX = coords[i].x;
                if (coords[i].x > maxX) maxX = coords[i].x;
                if (coords[i].y < minY) minY = coords[i].y;
                if (coords[i].y > maxY) maxY = coords[i].y;
            }
            float w = maxX - minX + 110.0f, h = maxY - minY + 110.0f;
            float s = CANVAS_W / w;
            float s2 = CANVAS_H / h;
            if (s2 < s) s = s2;
            if (s > 1.25f) s = 1.25f;
            float f = dt * 6.0f; if (f > 1.0f) f = 1.0f;
            zoom += (s - zoom) * f;
            cx += ((minX + maxX) / 2.0f - cx) * f;
            cy += ((minY + maxY) / 2.0f - cy) * f;
        }
    }

    sf::View makeView() const {
        sf::View v;
        v.setSize({ CANVAS_W / zoom, CANVAS_H / zoom });
        v.setCenter({ cx, cy });
        v.setViewport(sf::FloatRect({ CANVAS_X / WIN_W, CANVAS_Y / WIN_H }, { CANVAS_W / WIN_W, CANVAS_H / WIN_H }));
        return v;
    }

    void draw(sf::RenderWindow& w) {
        rd->rect(w, CANVAS_X, CANVAS_Y, CANVAS_W, CANVAS_H, sf::Color(36, 24, 54, 150), PAL_PANEL_EDGE, 2.0f); // translucent so level backgrounds show through
        w.setView(makeView());
        float R = heapView ? 21.0f : 23.0f;
        // edges
        for (int i = 0; i < count; i++) {
            int id = coords[i].id, p = coords[i].parentId;
            if (id < 0 || id >= MAXID || p < 0 || p >= MAXID || !known[p]) continue;
            sf::Color c = effMode(id) == NM_SKIPPED ? PAL_GREY : sf::Color(160, 120, 200);
            rd->line(w, px[p], py[p], px[id], py[id], c, 2.5f);
        }
        // nodes
        for (int i = 0; i < count; i++) {
            int id = coords[i].id;
            if (id < 0 || id >= MAXID) continue;
            int m = effMode(id);
            sf::CircleShape c(R);
            c.setOrigin({ R, R });
            c.setPosition({ px[id], py[id] });
            c.setFillColor(modeFill(m));
            c.setOutlineThickness(3.0f);
            c.setOutlineColor(modeOutline(m));
            w.draw(c);
            char v[16];
            {
                int bp = 0;
                v[0] = '\0';
                appendInt(v, (int)sizeof(v), bp, coords[i].value);
            }
            rd->text(w, v, (unsigned)(coords[i].value > 99 || coords[i].value < -9 ? 14 : 17), px[id], py[id] - 1, PAL_TEXT, true);
            if (modeTag(m)[0]) rd->text(w, modeTag(m), 11, px[id], py[id] - R - 9, modeOutline(m), true);
            if (heapView) { char ix[12]; { int bp = 0; ix[0] = '\0'; appendStr(ix, (int)sizeof(ix), bp, "["); appendInt(ix, (int)sizeof(ix), bp, id); appendStr(ix, (int)sizeof(ix), bp, "]"); } rd->text(w, ix, 11, px[id], py[id] + R + 9, PAL_DIM, true); }
            else if (badge[id][0]) rd->text(w, badge[id], 12, px[id], py[id] + R + 9, sf::Color(255, 235, 170), true);
        }
        w.setView(w.getDefaultView());
    }

    bool insideCanvas(sf::Vector2i p) const {
        return p.x >= CANVAS_X && p.x < CANVAS_X + CANVAS_W && p.y >= CANVAS_Y && p.y < CANVAS_Y + CANVAS_H;
    }

    // id (or heap index) of the node under a pixel, -1 if none
    int hit(sf::RenderWindow& w, sf::Vector2i pixel) {
        if (!insideCanvas(pixel)) return -1;
        sf::Vector2f world = w.mapPixelToCoords(pixel, makeView());
        float R = (heapView ? 21.0f : 23.0f) + 4.0f;
        for (int i = 0; i < count; i++) {
            int id = coords[i].id;
            if (id < 0 || id >= MAXID) continue;
            float dx = world.x - px[id], dy = world.y - py[id];
            if (dx * dx + dy * dy <= R * R) return id;
        }
        return -1;
    }

    void onWheel(float delta, sf::Vector2i pixel) {
        if (!insideCanvas(pixel)) return;
        zoom *= (1.0f + 0.12f * delta > 0.3f) ? (1.0f + 0.12f * delta) : 0.3f;   // ~1.12 per wheel notch
        if (zoom < 0.15f) zoom = 0.15f;
        if (zoom > 3.0f) zoom = 3.0f;
        autoFit = false;
    }
    void startDrag(sf::Vector2i pixel) { dragging = true; lastMouse = pixel; }
    void moveDrag(sf::Vector2i pixel) {
        if (!dragging) return;
        cx -= (float)(pixel.x - lastMouse.x) / zoom;
        cy -= (float)(pixel.y - lastMouse.y) / zoom;
        lastMouse = pixel;
        autoFit = false;
    }
    void endDrag() { dragging = false; }
    void fit() { autoFit = true; }

    // Hover tooltip: key, height, balance factor, size, depth (spec 6.3)
    void drawTooltip(sf::RenderWindow& w, sf::Vector2i pixel, const BinaryTree* tree) {
        int id = hit(w, pixel);
        if (id < 0) return;
        char buf[160];
        if (heapView || !tree) {
            int parent = id > 0 ? (id - 1) / 2 : -1;
            {
                int bp = 0;
                buf[0] = '\0';
                appendStr(buf, (int)sizeof(buf), bp, "array index ");
                appendInt(buf, (int)sizeof(buf), bp, id);
                appendStr(buf, (int)sizeof(buf), bp, " | parent ");
                appendInt(buf, (int)sizeof(buf), bp, parent);
                appendStr(buf, (int)sizeof(buf), bp, " | children ");
                appendInt(buf, (int)sizeof(buf), bp, 2 * id + 1);
                appendStr(buf, (int)sizeof(buf), bp, ",");
                appendInt(buf, (int)sizeof(buf), bp, 2 * id + 2);
            }
        }
        else {
            TreeNode* n = tree->findById(tree->getRoot(), id);
            if (!n) return;
            int hl = tree->height(n->left), hr = tree->height(n->right);
            {
                int bp = 0;
                buf[0] = '\0';
                appendStr(buf, (int)sizeof(buf), bp, "key ");
                appendInt(buf, (int)sizeof(buf), bp, n->value);
                appendStr(buf, (int)sizeof(buf), bp, " | height ");
                appendInt(buf, (int)sizeof(buf), bp, tree->height(n));
                appendStr(buf, (int)sizeof(buf), bp, " | bf ");
                int sv = hl - hr;
                if (sv >= 0) appendStr(buf, (int)sizeof(buf), bp, "+");
                appendInt(buf, (int)sizeof(buf), bp, sv);
                appendStr(buf, (int)sizeof(buf), bp, " | size ");
                appendInt(buf, (int)sizeof(buf), bp, tree->countNodes(n));
                appendStr(buf, (int)sizeof(buf), bp, " | depth ");
                appendInt(buf, (int)sizeof(buf), bp, tree->depthOf(id));
            }
        }
        float x = (float)pixel.x + 14.0f, y = (float)pixel.y + 14.0f;
        if (x > WIN_W - 430) x = WIN_W - 430;
        rd->rect(w, x, y, 420, 26, sf::Color(20, 12, 30, 235), PAL_GOLD, 1.5f);
        rd->text(w, buf, 14, x + 8, y + 4, PAL_TEXT);
    }
};

#endif