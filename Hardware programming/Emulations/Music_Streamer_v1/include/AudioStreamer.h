#ifndef _AUDIO_STREAMER__H
#define _AUDIO_STREAMER__H

#include <string>
#include "AudioFile.h"
#include "LyricsFile.h"
#include "DSP_Effects.h"
#include <alsa/asoundlib.h>
#include "minimp3.h"

#define BUFF_SIZE (MINIMP3_MAX_SAMPLES_PER_FRAME * sizeof(int16_t))  // in bytes
#define HIGH_LIMIT 1.0f
#define LOW_LIMIT 0.0f
#define DELTA 0.1f

// Minimp3 operates best when fetching a buffer size that can safely hold at least one complete compressed frame
#define MP3_INPUT_BUF_SIZE 8192

enum AudioFileFormat {
    AUDIOFILE_WAV,
    AUDIOFILE_MP3,
    AUDIOFILE_UNKNOWN
};

typedef struct {
    mp3dec_t            mp3Decoder;
    mp3dec_frame_info_t mp3FrameInfo;

    uint8_t mp3InputBuf[MP3_INPUT_BUF_SIZE];
    size_t  mp3BufValidBytes = 0;
    

    int16_t audioBuf[BUFF_SIZE / sizeof(int16_t)];

    AudioFile       audioFile;
    AudioFileFormat audioFileFormat;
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

    snd_pcm_t *pcm;

    void showINFO   (void);
    void ALSA_BEGIN (_snd_pcm_format format);
    void ALSA_END   (void);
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