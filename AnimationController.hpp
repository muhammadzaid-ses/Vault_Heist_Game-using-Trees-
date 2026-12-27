#ifndef ANIMATION_CONTROLLER_HPP
#define ANIMATION_CONTROLLER_HPP

// Plays an EventLog back one event at a time (timing, pause, step, speed, scrubber).
// The model has already applied the operation; the controller only decides what the
// GUI shows "now". Node motion is eased separately by the renderer.
class AnimationController {
private:
    int playhead;     // number of events already played
    float timer;
    float speed;      // 1.0 = normal
    bool paused;
    float stepTime;   // seconds per event at speed 1

public:
    AnimationController() : playhead(0), timer(0.0f), speed(1.0f), paused(false), stepTime(0.40f) {}

    void reset() { playhead = 0; timer = 0.0f; }
    void setSpeed(float s) { speed = s < 0.25f ? 0.25f : (s > 4.0f ? 4.0f : s); }
    float getSpeed() const { return speed; }
    void togglePause() { paused = !paused; }
    bool isPaused() const { return paused; }
    int getPlayhead() const { return playhead; }
    bool isIdle(int total) const { return playhead >= total; }
    float progress(int total) const { return total <= 0 ? 1.0f : (float)playhead / (float)total; }

    // Returns how many events were newly played: indices [getPlayhead()-n, getPlayhead())
    int update(float dt, int total) {
        if (paused || playhead >= total) { if (playhead >= total) timer = 0.0f; return 0; }
        timer += dt * speed;
        int played = 0;
        while (timer >= stepTime && playhead < total) { timer -= stepTime; playhead++; played++; }
        return played;
    }
    int stepForward(int total) { if (playhead < total) { playhead++; return 1; } return 0; }
    void stepBack() { if (playhead > 0) playhead--; }
    void skipToEnd(int total) { playhead = total; timer = 0.0f; }
    void clampTo(int total) { if (playhead > total) playhead = total; }
};

#endif
