#include "globals.h"
#include <string>

AppState app;
Settings settings = {
    .rootPasswd = "",
    .WiFi_Passwd = "12345678",
    .WiFi_SSID = "SigmaDelta",
    .scroll_wrapping = false,
    .brightness = 255
};

// std::string MUSICS_DIRECTORY = "/SigmaDelta/Musics/wav/";
std::string MUSICS_DIRECTORY = "/SigmaDelta/Musics/mp3/";
// std::string MUSICS_DIRECTORY = "/SigmaDelta/Musics/mp4/";
// std::string MUSICS_DIRECTORY = "/SigmaDelta/Musics/webm/";
// std::string MUSICS_DIRECTORY = "/SigmaDelta/Musics/flac/";
std::string LYRICS_DIRECTORY = "/SigmaDelta/Lyrics/";

uint32_t TFT_WRITE_FREQUENCY = 40000000U;

float masterGain = 0.5f;
float bassGain = 100.0f / 100.0f;
float midGain = 100.0f / 100.0f;
float treGain = 100.0f / 100.0f;

float reverbMix = 0.0f; // wet amount
float reverbFeedback = 0.0f;

float junoRate = 0.00f;
float junoDepth = 000.0f;
float junoMix = 0.00f;