#ifndef SCORE_SYSTEM_HPP
#define SCORE_SYSTEM_HPP

#include <fstream>
#include "Util.hpp"

// Alarm meter, penalties, stars and score (spec section 2.2 / 2.4)
class ScoreSystem {
private:
    int optimal;
    int capacity;
    int steps;          // plain steps (visits / comparisons / actions)
    int penaltyAlarm;   // alarm added by penalties
    int penaltyPoints;  // points removed by penalties
    int penaltyCount;
    int bonus;
    int hintsUsed;

public:
    ScoreSystem() { init(1); }

    void init(int optimalSteps) {
        optimal = optimalSteps < 1 ? 1 : optimalSteps;
        capacity = (3 * optimal + 1) / 2 + 2; // ceil(1.5 * optimal) + 2
        steps = 0; penaltyAlarm = 0; penaltyPoints = 0; penaltyCount = 0; bonus = 0; hintsUsed = 0;
    }

    void addStep(int n = 1) { steps += n; }
    void addPenalty(int alarmCost, int points = 0) { penaltyAlarm += alarmCost; penaltyPoints += points; penaltyCount++; }
    void addBonus(int b) { bonus += b; }
    void useHint() { hintsUsed++; }
    void setCapacity(int c) { capacity = c; }

    int getOptimal() const { return optimal; }
    int getCapacity() const { return capacity; }
    int getSteps() const { return steps; }
    int getAlarm() const { return steps + penaltyAlarm; }
    int getPenaltyCount() const { return penaltyCount; }
    int getHints() const { return hintsUsed; }
    bool isFull() const { return getAlarm() >= capacity; }

    int getScore() const {
        int s = 1000 - 10 * getAlarm() - penaltyPoints + bonus;
        return s < 0 ? 0 : s;
    }

    // 0 stars = alarm full (retry)
    int getStars() const {
        if (isFull()) return 0;
        int st = 1;
        if (4 * steps <= 5 * optimal && penaltyCount <= 1) st = 2;
        if (steps <= optimal && penaltyCount == 0) st = 3;
        if (hintsUsed > 0 && st > 2) st = 2; // hint caps the rating
        return st;
    }
};

// Local leaderboard for Endless mode (top 10 survival times in seconds)
class Leaderboard {
private:
    int scores[10];
    int count;
public:
    Leaderboard() : count(0) { for (int i = 0; i < 10; i++) scores[i] = 0; }
    int getCount() const { return count; }
    int get(int i) const { return scores[i]; }

    void load(const char* path) {
        count = 0;
        std::ifstream in(path);
        if (!in.is_open()) return;
        int v;
        while (count < 10 && (in >> v)) scores[count++] = v;
    }
    void save(const char* path) const {
        std::ofstream out(path);
        if (!out.is_open()) return;
        for (int i = 0; i < count; i++) out << scores[i] << '\n';
    }
    // returns the rank (0-based) or -1 if it did not make the board
    int add(int score) {
        int pos = count;
        for (int i = 0; i < count; i++) if (score > scores[i]) { pos = i; break; }
        if (pos >= 10) return -1;
        if (count < 10) count++;
        for (int i = count - 1; i > pos; i--) scores[i] = scores[i - 1];
        scores[pos] = score;
        return pos;
    }
};

#endif