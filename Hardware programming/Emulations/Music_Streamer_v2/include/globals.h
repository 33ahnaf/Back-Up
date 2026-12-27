#ifndef _GLOBALS__H
#define _GLOBALS__H

#include <stdint.h>
#include <string>

enum Screen {
    SCREEN_MENU,
    SCREEN_SONG_BROWSER,
    SCREEN_AUDIO_PLAYER
};

enum DisplayType {
    TFT_320x240,
    LCD_20x4
};

typedef struct {
    Screen currentScreen = SCREEN_MENU;
    DisplayType display;

    std::string selectedSong;

    bool isPlaying = false;
} AppState;

typedef struct {
    std::string rootPasswd;
    std::string WiFi_Passwd;
    std::string WiFi_SSID;
    bool scroll_wrapping;
    uint8_t brightness;
} Settings;


extern uint64_t reactor_avg_left;
extern uint64_t reactor_avg_right;

extern Settings settings;
extern AppState app;

extern std::string MUSICS_DIRECTORY;
extern std::string LYRICS_DIRECTORY;

extern float masterGain;
extern float bassGain;
extern float midGain;
extern float treGain;

extern float reverbMix;
extern float reverbFeedback;

extern float junoRate;
extern float junoDepth;
extern float junoMix;

#endif