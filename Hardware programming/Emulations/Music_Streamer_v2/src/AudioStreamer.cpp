#include "AudioStreamer.h"
#include "globals.h"
#include "MISC.h"
#include <cstdio>

#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"

#define MODULE_NAME "AudioStreamer"

AudioStreamer audio;

void AudioStreamer::load(std::string src){
    audioFileFormat = checkFileFormat(src);

    junoR.phase1 = 3.141592f;
    junoR.phase2 = 0.0f;
    junoL.phase1 = 0.0f;
    junoL.phase2 = 3.141592f;

    std::string audioPath = MUSICS_DIRECTORY + src;
    std::string lyricsPath =  LYRICS_DIRECTORY + src.substr(0, std::string(src).find_last_of(".")) + ".lrc";  // currently lyrics operates by defining song.mp3 and song.wav the same and turning it into song.lrc no matter the real filename
    // printf("\n\n%s\n\n", audioPath.c_str());
    // printf("\n\n%s\n\n", lyricsPath.c_str());

    audioFile.stream = fopen(audioPath.c_str(), "rb");
    isLyricsAvailable = lyricsFile.load(lyricsPath);

    if(!audioFile.stream){
        printf("Error: Cannot open source file! [%s]\n", MODULE_NAME);
        app.isPlaying = false;
        return;
    }


    switch(audioFileFormat){
        case AUDIOFILE_WAV:
            audioFile.initWav();
            fseek(audioFile.stream, audioFile.header_size, SEEK_SET);
            break;
        
        case AUDIOFILE_MP3:
            mp3dec_init(&mp3Decoder);
            mp3BufValidBytes = 0;

            audioFile.sample_rate = 44100; // Baseline assumption, updated dynamically on first frame read
            audioFile.header_size = 0;

            fseek(audioFile.stream, 0, SEEK_END);
            audioFile.file_size = ftell(audioFile.stream);
            rewind(audioFile.stream);

            audioFile.data_size = audioFile.file_size;
            break;
        
        case AUDIOFILE_UNKNOWN:
            printf("Error: Unknown file format! [%s]\n", MODULE_NAME);
            app.isPlaying = false;
            return;
    }

    ALSA_BEGIN(SND_PCM_FORMAT_S16_LE);
    Reverb_Juno_allocate_all(audioFile.sample_rate, &revL, &revR, &junoL, &junoR);

    printf("Now playing: %s\tSample rate: %u\n", src.c_str(), audioFile.sample_rate);
    isLoaded = true;
    isUnloaded = false;
}

void AudioStreamer::unload(void){
    Reverb_Juno_release_all(&revL, &revR, &junoL, &junoR);
    ALSA_END();
    lyricsFile.unload();
    if(audioFile.stream)
        fclose(audioFile.stream);
    audioFile.stream = NULL;
    printf("\nExiting from Streamer...\n");
    isLoaded = false;
    isUnloaded = true;
    app.isPlaying = false;
}

void AudioStreamer::update(void){
    
    if(app.isPlaying && !isLoaded)
        load(app.selectedSong);

    if(!app.isPlaying){
        if(isLoaded && !isUnloaded){
            unload();
            return;
        }else{
            usleep(100 * 1000);
            return;
        }
    }
    
    if(pauseAudio == true){
        usleep(100 * 1000);
        return;
    }
    


    if(audioFileFormat == AUDIOFILE_WAV){
        // - - - WAV - - -
        bytesRead = fread(audioBuf, 1, BUFF_SIZE, audioFile.stream);
        if(bytesRead == 0){
            if(feof(audioFile.stream)){
                app.isPlaying = false;
                usleep(100 * 1000);
            } return;
        }
        samplesRead = bytesRead / sizeof(int16_t);

    }

    else if(audioFileFormat == AUDIOFILE_MP3){
        // - - - MP3 - - - (ring buffering)

        // Shift remaining unparsed bytes to the front of the input stream buffer
        // if(mp3BufValidBytes > 0 && mp3BufValidBytes < MP3_INPUT_BUF_SIZE)
            // memmove(mp3InputBuf, mp3InputBuf + (MP3_INPUT_BUF_SIZE - mp3BufValidBytes), mp3BufValidBytes);
        
        // Replenish missing room space from stream storage
        size_t spaceAvailable = MP3_INPUT_BUF_SIZE - mp3BufValidBytes;
        if(spaceAvailable > 0 && !feof(audioFile.stream)) {
            size_t readCount = fread(mp3InputBuf + mp3BufValidBytes, 1, spaceAvailable, audioFile.stream);
            mp3BufValidBytes += readCount;
        }

        if(mp3BufValidBytes == 0){
            app.isPlaying = false;
            usleep(100 * 1000);
            return;
        }

        // Temporary array execution allocation required by minimp3 context framing limits
        short scratchFrameBuf[MINIMP3_MAX_SAMPLES_PER_FRAME];

        // Decode an individual encoded frame structure
        int samplesDecoded = mp3dec_decode_frame(&mp3Decoder, mp3InputBuf, mp3BufValidBytes, scratchFrameBuf, &mp3FrameInfo);

        // Advance stream pointer coordinates based on processed parsing boundaries
        if(mp3FrameInfo.frame_bytes > 0){
            mp3BufValidBytes -= mp3FrameInfo.frame_bytes;
            if(mp3BufValidBytes > 0)
                memmove(mp3InputBuf, mp3InputBuf + mp3FrameInfo.frame_bytes, mp3BufValidBytes);
        }

        // If skipped/bad data occurred without decoding audio samples, break out early to try next loop iteration
        if(samplesDecoded <= 0) {
            if(mp3FrameInfo.frame_bytes == 0){
                // Prevent infinite deadlocks if stream context runs completely dry or corrupted
                if(feof(audioFile.stream))
                    mp3BufValidBytes = 0;
                else if(mp3BufValidBytes > 0){
                    mp3BufValidBytes--;
                    memmove(mp3InputBuf, mp3InputBuf + 1, mp3BufValidBytes);
                }
            }
            return;
        }

        // Check for sudden runtime dynamic Sample Rate alterations
        if(mp3FrameInfo.hz != (int)audioFile.sample_rate){
            audioFile.sample_rate = mp3FrameInfo.hz;
            ALSA_END();
            ALSA_BEGIN(SND_PCM_FORMAT_S16_LE);
            Reverb_Juno_release_all(&revL, &revR, &junoL, &junoR);
            Reverb_Juno_allocate_all(audioFile.sample_rate, &revL, &revR, &junoL, &junoR);
        }

        // Safely populate our active structural processing output buffer (`audioBuf`)
        samplesRead = samplesDecoded * mp3FrameInfo.channels;

        // Clamp output if frame capacity breaches `audioBuf` limits to preserve memory boundaries
        if(samplesRead > (BUFF_SIZE / sizeof(int16_t))){
            samplesRead = (BUFF_SIZE / sizeof(int16_t));
        }
        memcpy(audioBuf, scratchFrameBuf, samplesRead * sizeof(int16_t));
    }
    


    for( outIndex = 0; outIndex < samplesRead; outIndex+=2){
        left.applyEQ( &audioBuf[outIndex],   &revL, &junoL);
        right.applyEQ(&audioBuf[outIndex+1], &revR, &junoR);

        reactor_avg_left  += (uint64_t) audioBuf[outIndex]   + INT16_MAX + 1;
        reactor_avg_right += (uint64_t) audioBuf[outIndex+1] + INT16_MAX + 1;
    }

    reactor_avg_left  = reactor_avg_left  / (outIndex+1 / 2.0);
    reactor_avg_right = reactor_avg_right / (outIndex+1 / 2.0);
    
    size_t bytesToSend = outIndex * sizeof(int16_t);
    size_t framesToSend = bytesToSend / 4; // because here 4 bytes = 1 frame = 2 channels * 16-bit depth;
    if(snd_pcm_writei(pcm, audioBuf, framesToSend) == -EPIPE)
        snd_pcm_prepare(pcm);
    
    currentTime = time(NULL);
    if(currentTime - previousTime >= 1 && !isLyricsAvailable){
        progressBar();
        previousTime = currentTime;
    }
    
    if(isLyricsAvailable)
        lyricsFile.render(&audioFile);
}

void AudioStreamer::fastForwardAudio(size_t milliseconds){
    size_t bytesToSkip = (audioFile.sample_rate*2*milliseconds*sizeof(int16_t)) / 1000;   // divide by 1000 as it takes milliseconds input, dont divide the milliseconds by 1000.0 because floating divisions are CPU expensive
    size_t currentPos = ftell(audioFile.stream);

    if(currentPos + bytesToSkip >= audioFile.file_size)
        fseek(audioFile.stream, audioFile.file_size - sizeof(int16_t), SEEK_SET);
    else
        fseek(audioFile.stream, currentPos + bytesToSkip, SEEK_SET);
    
    mp3BufValidBytes = 0;
    printf("\nCurrent position: %ldth byte\n", ftell(audioFile.stream));
}

void AudioStreamer::rewindAudio(size_t milliseconds){
    size_t bytesToRewind = (audioFile.sample_rate*2*milliseconds*sizeof(int16_t)) / 1000;   // divide by 1000 as it takes milliseconds input, dont divide the milliseconds by 1000.0 because floating divisions are CPU expensive
    size_t currentPos = ftell(audioFile.stream);

    if(currentPos >= audioFile.header_size + bytesToRewind)
        fseek(audioFile.stream, currentPos - bytesToRewind, SEEK_SET);
    else
        fseek(audioFile.stream, audioFile.header_size, SEEK_SET);
    
    mp3BufValidBytes = 0;
    printf("\nCurrent position: %ldth byte\n", ftell(audioFile.stream));
}

void AudioStreamer::progressBar(void){
    if(audioFile.data_size == 0) return;

    size_t currentPos     = ftell(audioFile.stream);
    size_t playedBytes    = currentPos > audioFile.header_size ? currentPos - audioFile.header_size : 0;
    size_t bytesPerSecond = audioFile.sample_rate * 2 * sizeof(int16_t); // 2 == channel

    size_t progress      = playedBytes * 100    / audioFile.data_size;
    size_t totalSeconds  = audioFile.data_size  / bytesPerSecond;
    size_t currentSecond = playedBytes          / bytesPerSecond;

    printf("\r%3ld%%", progress);
    printf(" [");
    for(size_t i = 0; i < 50; i++){
        if(i < progress/2)
            putchar('+');
        else
            putchar(' ');
    }
    printf("]\t%02ld:%02ld / %02ld:%02ld", currentSecond/60, currentSecond%60, totalSeconds/60, totalSeconds%60);
    fflush(stdout);
}

void AudioStreamer::showINFO(void){
    printf("\nmstrGain: %1.2f bass: %1.1f  mid: %1.1f  tre: %1.1f     junoRate: %1.2f  junoDepth: %4.1f  junoMix: %1.2f     reverbMix: %1.2f  reverbFB: %1.2f\n", masterGain, bassGain, midGain, treGain, junoRate, junoDepth, junoMix, reverbMix, reverbFeedback);
}

AudioFileFormat AudioStreamer::checkFileFormat(std::string src){
    auto dotPos = src.rfind('.');
    if(dotPos == std::string::npos)  return AUDIOFILE_UNKNOWN;
    std::string ext = src.substr(dotPos);

    if(ext == ".mp3" || ext == ".MP3") return AUDIOFILE_MP3;
    if(ext == ".wav" || ext == ".WAV") return AUDIOFILE_WAV;
    return AUDIOFILE_UNKNOWN;
}

void AudioStreamer::ALSA_BEGIN(_snd_pcm_format format){
    int rv = snd_pcm_open(&pcm, "pulse", SND_PCM_STREAM_PLAYBACK, 0);
    if(rv < 0){
        printf("Error: %s [%s]\n", snd_strerror(rv), MODULE_NAME);
        return;
    }

    snd_pcm_set_params(
        pcm,
        format,
        SND_PCM_ACCESS_RW_INTERLEAVED,
        2, // Stereo (channels)
        audioFile.sample_rate,
        0,
        500000
    );
}

void AudioStreamer::ALSA_END(void){
    snd_pcm_drain(pcm);
    snd_pcm_close(pcm);
}
