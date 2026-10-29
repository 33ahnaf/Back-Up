#ifndef _AUDIO_STREAMER__H
#define _AUDIO_STREAMER__H

#include <stdint.h>
#include "AudioFile.h"
#include "LyricsFile.h"
#include "DSP_Effects.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"

#define BUFF_SIZE 1024 // in bytes
#define HIGH_LIMIT 1.0f
#define LOW_LIMIT 0.0f
#define DELTA 0.1f

enum AudioFileFormat {
    AUDIOFILE_WAV,
    AUDIOFILE_MP3,
    AUDIOFILE_UNKNOWN
};

typedef struct {
    MP3DecoderHelix helixDecoder;
    EncodedAudioStream *mp3Stream = nullptr;

    int16_t audioBuf  [BUFF_SIZE / sizeof(int16_t)];
    // uint8_t mp3ReadBuf[BUFF_SIZE / sizeof(uint8_t)];

    AudioFile       audioFile;
    AudioFileFormat   audioFileFormat;
    LyricsFile      lyricsFile;

    EQState left  = {0};
    EQState right = {0};
    ReverbState revL = {0};
    ReverbState revR = {0};
    JunoState junoL = {0};
    JunoState junoR = {0};

    size_t bytesRead;
    size_t samplesRead;
    size_t bytesWritten;
    size_t outIndex;

    bool pauseAudio = false;
    bool isLyricsAvailable;
    bool isLoaded = false;
    bool isUnloaded = false;

    time_t currentTime;
    time_t previousTime;

    // void dacLow     (void);
    void showINFO   (void);
    void i2s_attach (uint32_t buffer_size, uint32_t sample_rate);
    void i2s_detach (void);
    AudioFileFormat checkFileFormat(std::string src);

    void fastForwardAudio (size_t milliseconds);
    void rewindAudio      (size_t milliseconds);
    void progressBar      (void);

    void load  (std::string src);
    void update(void);
    void unload(void);
} AudioStreamer;

extern AudioStreamer audio;



#endif