#ifndef AUDIO_HPP
#define AUDIO_HPP

#include <SFML/Audio.hpp>

const int SFX_INSERT = 0;
const int SFX_DELETE = 1;
const int SFX_WIN = 2; 
const int SFX_FAIL = 3; 
const int SFX_CLICK = 4;   
const int SFX_CONFIRM = 5;  
const int SFX_ERROR = 6;   
const int SFX_COUNT = 7;
class AudioManager {
private:
    static const int POOL = 4;          // overlapping copies per effect
    sf::Music music;
    sf::SoundBuffer buf[SFX_COUNT];
    bool bufOk[SFX_COUNT];
    sf::Sound* snd[SFX_COUNT][POOL];
    int nextSlot[SFX_COUNT];
    bool musicOk;
    bool muted;
    float musicPct, sfxPct;

public:
    AudioManager() : musicOk(false), muted(false), musicPct(40.0f), sfxPct(80.0f) {
        const char* files[SFX_COUNT] = {
            "insert.wav", "delete.wav",
            "level_complete.wav", "level_failed.wav",
            "click.wav", "confirm.wav", "error.wav"
        };
        for (int i = 0; i < SFX_COUNT; i++) {
            nextSlot[i] = 0;
            bufOk[i] = buf[i].loadFromFile(files[i]);
            for (int j = 0; j < POOL; j++) {
                snd[i][j] = nullptr;
                if (bufOk[i]) {
                    snd[i][j] = new sf::Sound(buf[i]);
                    snd[i][j]->setVolume(sfxPct);
                }
            }
        }
    }

    ~AudioManager() {
        for (int i = 0; i < SFX_COUNT; i++)
            for (int j = 0; j < POOL; j++) { delete snd[i][j]; snd[i][j] = nullptr; }
    }
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Start the soundtrack once; it loops forever and is never restarted between screens.
    void startMusic() {
        if (musicOk) return;
        musicOk = music.openFromFile("soundtrack.wav");
        if (!musicOk) return;
        music.setLooping(true);
        music.setVolume(musicPct);   // keep it under the sound effects
        music.play();
    }

    // Volumes are 0..10 (as saved in Settings).
    void setVolumes(int musicVol, int sfxVol) {
        if (musicVol < 0) musicVol = 0;
        if (musicVol > 10) musicVol = 10;
        if (sfxVol < 0) sfxVol = 0;
        if (sfxVol > 10) sfxVol = 10;
        musicPct = musicVol * 10.0f;
        sfxPct = sfxVol * 10.0f;
        music.setVolume(musicPct);
        for (int i = 0; i < SFX_COUNT; i++)
            for (int j = 0; j < POOL; j++)
                if (snd[i][j]) snd[i][j]->setVolume(sfxPct);
    }

    // Mute / unmute everything (music + effects) without touching the saved volumes.
    void toggleMute() {
        muted = !muted;
        sf::Listener::setGlobalVolume(muted ? 0.0f : 100.0f);
    }
    bool isMuted() const { return muted; }

    void play(int id) {
        if (id < 0 || id >= SFX_COUNT || !bufOk[id]) return;
        sf::Sound* s = snd[id][nextSlot[id]];
        nextSlot[id] = (nextSlot[id] + 1) % POOL;
        if (s) s->play();
    }
};

// main() creates the one AudioManager and points this at it.
// Screens call playSfx(); it does nothing if audio was never set up (e.g. in tests).
AudioManager* g_audio = nullptr;
void playSfx(int id) { if (g_audio) g_audio->play(id); }

#endif