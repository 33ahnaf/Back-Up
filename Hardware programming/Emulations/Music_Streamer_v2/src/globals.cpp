#include "globals.h"

AppState app;
Settings settings = {
    .rootPasswd = "",
    .WiFi_Passwd = "12345678",
    .WiFi_SSID = "SigmaDelta",
    .scroll_wrapping = false,
    .brightness = 255
};

uint64_t reactor_avg_left  = 0;
uint64_t reactor_avg_right = 0;

std::string MUSICS_DIRECTORY = "./assets/Musics/";
std::string LYRICS_DIRECTORY = "./assets/Lyrics/";

float masterGain = 0.5f;
float bassGain = 100.0f / 100.0f;
float midGain = 100.0f / 100.0f;
float treGain = 100.0f / 100.0f;

float reverbMix = 0.00f; //wet amount
float reverbFeedback = 0.00f;

float junoRate = 0.00f; // 0.05f
float junoDepth = 000.0f; // 800.0f
float junoMix = 0.00f; // 0.4f