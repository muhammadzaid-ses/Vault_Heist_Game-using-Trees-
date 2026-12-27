#ifndef EVENT_LOG_HPP
#define EVENT_LOG_HPP

// Event types (integer constants - no enums, as per project style)
const int EV_VISIT = 0;
const int EV_COMPARE = 1;
const int EV_INSERT = 2;
const int EV_UNLINK = 3;
const int EV_SWAP_VALUE = 4;
const int EV_ROTATE = 5;
const int EV_UPDATE_HEIGHT = 6;
const int EV_UPDATE_SIZE = 7;
const int EV_BALANCE_ALERT = 8;
const int EV_HIGHLIGHT_SUBTREE = 9;
const int EV_HEAP_BUILD = 10;
const int EV_HEAP_SWAP = 11;
const int EV_HEAPIFY_START = 12;
const int EV_HEAPIFY_DONE = 13;
const int EV_EXTRACT_MAX = 14;
const int EV_MARK_SORTED = 15;
const int EV_HEAP_SIZE_CHANGE = 16;
const int EV_HEAP_SORT_COMPLETE = 17;
const int EV_DONE = 18;

// Rotation kinds
const int ROT_LL = 0;
const int ROT_RR = 1;
const int ROT_LR = 2;
const int ROT_RL = 3;

// Subtree highlight modes
const int HL_VISITED = 0;
const int HL_SKIPPED = 1;
const int HL_RESULT = 2;

// One record. Payload meaning depends on type (see eventToString).
// c / d carry the data needed to invert the event (old values).
struct Event {
    int type;
    int a, b, c, d;
};

class EventLog {
private:
    Event* items;
    int count;
    int cap;

    void grow() {
        int newCap = cap * 2;
        Event* n = new Event[newCap];
        for (int i = 0; i < count; i++) n[i] = items[i];
        delete[] items;
        items = n;
        cap = newCap;
    }

public:
    EventLog() : items(new Event[256]), count(0), cap(256) {}
    ~EventLog() { delete[] items; }
    EventLog(const EventLog&) = delete;
    EventLog& operator=(const EventLog&) = delete;

    void add(int type, int a = 0, int b = 0, int c = 0, int d = 0) {
        if (count == cap) grow();
        Event e; e.type = type; e.a = a; e.b = b; e.c = c; e.d = d;
        items[count++] = e;
    }
    void clear() { count = 0; }
    int size() const { return count; }
    const Event& get(int i) const { return items[i]; }

    // Copies this log into 'out' in reverse order (used for undo).
    void reversedInto(EventLog& out) const {
        out.clear();
        for (int i = count - 1; i >= 0; i--) out.add(items[i].type, items[i].a, items[i].b, items[i].c, items[i].d);
    }
};

const char* rotationName(int r) {
    if (r == ROT_LL) return "LL (right rotation)";
    if (r == ROT_RR) return "RR (left rotation)";
    if (r == ROT_LR) return "LR (double)";
    return "RL (double)";
}

void appendStr(char* buf, int n, int& pos, const char* s) {
    if (!s || n <= 0) return;
    while (*s != '\0' && pos < n - 1) {
        buf[pos++] = *s++;
    }
    buf[pos] = '\0';
}
void appendInt(char* buf, int n, int& pos, int val) {
    if (n <= 0 || pos >= n - 1) return;
    if (val == 0) {
        buf[pos++] = '0';
        buf[pos] = '\0';
        return;
    }

    long num = val; // Prevents overflow if val == -2147483648
    if (num < 0) {
        buf[pos++] = '-';
        num = -num;
    }

    char temp[24];
    int tIdx = 0;
    while (num > 0) {
        temp[tIdx++] = static_cast<char>('0' + (num % 10));
        num /= 10;
    }

    while (tIdx > 0 && pos < n - 1) {
        buf[pos++] = temp[--tIdx];
    }
    buf[pos] = '\0';
}

void eventToString(const Event& e, char* buf, int n) {
    if (!buf || n <= 0) return;
    int pos = 0;
    buf[0] = '\0';

    switch (e.type) {
    case EV_VISIT:
        appendStr(buf, n, pos, "VISIT room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " (alarm +1)");
        break;
    case EV_COMPARE:
        appendStr(buf, n, pos, "COMPARE key ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, " with room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, ": ");
        appendStr(buf, n, pos, e.c < 0 ? "go left" : (e.c > 0 ? "go right" : "match"));
        break;
    case EV_INSERT:
        appendStr(buf, n, pos, "INSERT room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " under ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, " (");
        appendStr(buf, n, pos, e.c ? "right" : "left");
        appendStr(buf, n, pos, ")");
        break;
    case EV_UNLINK:
        appendStr(buf, n, pos, "UNLINK room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " from ");
        appendInt(buf, n, pos, e.b);
        break;
    case EV_SWAP_VALUE:
        appendStr(buf, n, pos, "SWAP_VALUE rooms ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " <-> ");
        appendInt(buf, n, pos, e.b);
        break;
    case EV_ROTATE:
        appendStr(buf, n, pos, "ROTATE ");
        appendStr(buf, n, pos, rotationName(e.a));
        appendStr(buf, n, pos, " at room ");
        appendInt(buf, n, pos, e.b);
        break;
    case EV_UPDATE_HEIGHT:
        appendStr(buf, n, pos, "UPDATE_HEIGHT room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, ": ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, " -> ");
        appendInt(buf, n, pos, e.c);
        break;
    case EV_UPDATE_SIZE:
        appendStr(buf, n, pos, "UPDATE_SIZE room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, ": ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, " -> ");
        appendInt(buf, n, pos, e.c);
        break;
    case EV_BALANCE_ALERT:
        appendStr(buf, n, pos, "BALANCE_ALERT room ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " (balance factor ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, ")");
        break;
    case EV_HIGHLIGHT_SUBTREE:
        appendStr(buf, n, pos, "SUBTREE ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, ": ");
        appendStr(buf, n, pos, e.b == HL_SKIPPED ? "skipped" : (e.b == HL_RESULT ? "in range" : "visited"));
        break;
    case EV_HEAP_BUILD:
        appendStr(buf, n, pos, "HEAP_BUILD on ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " items");
        break;
    case EV_HEAP_SWAP:
        appendStr(buf, n, pos, "HEAP_SWAP a[");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, "]=");
        appendInt(buf, n, pos, e.c);
        appendStr(buf, n, pos, " <-> a[");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, "]=");
        appendInt(buf, n, pos, e.d);
        break;
    case EV_HEAPIFY_START:
        appendStr(buf, n, pos, "HEAPIFY_START index ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, ", heap size ");
        appendInt(buf, n, pos, e.b);
        break;
    case EV_HEAPIFY_DONE:
        appendStr(buf, n, pos, "HEAPIFY_DONE settled at index ");
        appendInt(buf, n, pos, e.a);
        break;
    case EV_EXTRACT_MAX:
        appendStr(buf, n, pos, "EXTRACT_MAX value ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " (root ");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, ", heap size ");
        appendInt(buf, n, pos, e.c);
        appendStr(buf, n, pos, ")");
        break;
    case EV_MARK_SORTED:
        appendStr(buf, n, pos, "MARK_SORTED a[");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, "]=");
        appendInt(buf, n, pos, e.b);
        appendStr(buf, n, pos, " joins sorted region");
        break;
    case EV_HEAP_SIZE_CHANGE:
        appendStr(buf, n, pos, "HEAP_SIZE_CHANGE ");
        appendInt(buf, n, pos, e.a);
        appendStr(buf, n, pos, " -> ");
        appendInt(buf, n, pos, e.b);
        break;
    case EV_HEAP_SORT_COMPLETE:
        appendStr(buf, n, pos, "HEAP_SORT_COMPLETE - final vault unlocked");
        break;
    default:
        appendStr(buf, n, pos, "DONE");
        break;
    }
}

#endif