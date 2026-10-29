#include "AudioStreamer.h"
#include <Arduino.h>
#include <stdint.h>
#include <string>
#include <SD_MMC.h>
#include <driver/i2s.h>
#include "globals.h"
#include "DSP_Effects.h"
#include "MISC.h"
#include "AudioFile.h"
#include "LyricsFile.h"
#include "AudioTools.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"

#define MODULE_NAME "AudioStreamer"

AudioStreamer audio;

void AudioStreamer::load(std::string src){
    audioFileFormat = checkFileFormat(src);

    junoR.phase1 = 3.141592f;
    junoR.phase2 = 0.0f;
    junoL.phase1 = 0.0f;
    junoL.phase2 = 3.141592f;

    std::string audioPath  = MUSICS_DIRECTORY + "/" + src;
    std::string lyricsPath =  LYRICS_DIRECTORY + "/" + src.substr(0, std::string(src).find_last_of(".")) + ".lrc";  // currently lyrics operates by defining song.mp3 and song.wav the same and turning it into song.lrc no matter the real filename

    audioFile.stream = SD_MMC.open(audioPath.c_str(), "r");
    isLyricsAvailable = lyricsFile.load(lyricsPath);

    if(!audioFile.stream){
        Serial.printf("Error: Cannot open source file! [%s]\n", MODULE_NAME);
        app.isPlaying = false;
        return;
    }

    switch(audioFileFormat){
        case AUDIOFILE_WAV:
            audioFile.initWav();
            audioFile.stream.seek(audioFile.header_size);
            break;
        
        case AUDIOFILE_MP3:
            mp3Stream = new EncodedAudioStream(&audioFile.stream, &helixDecoder);
            mp3Stream->begin();

            audioFile.sample_rate = 44100;
            audioFile.header_size = 0;
            audioFile.file_size = audioFile.stream.size();
            audioFile.data_size = audioFile.file_size;
            break;
        
        case AUDIOFILE_UNKNOWN:
            Serial.printf("Error: Unknown file format! [%s]\n", MODULE_NAME);
            app.isPlaying = false;
            return;
    }
    
    i2s_attach(BUFF_SIZE, audioFile.sample_rate);
    Reverb_Juno_allocate_all(audioFile.sample_rate, &revL, &revR, &junoL, &junoR);

    Serial.printf("Now playing: %s\tSample rate: %u\n", src.c_str(), audioFile.sample_rate);
    isLoaded = true;
    isUnloaded = false;
}

void AudioStreamer::unload(void){
    if(audioFileFormat == AUDIOFILE_MP3){
        if(mp3Stream != nullptr){
            mp3Stream->end();
            delete mp3Stream;
            mp3Stream = nullptr;
        }
    }
    
    Reverb_Juno_release_all(&revL, &revR, &junoL, &junoR);
    i2s_detach();
    lyricsFile.unload();
    audioFile.stream.close();
    Serial.printf("\nExiting from Streamer...\n");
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
            delay(100);
            return;
        }
    }

    if(pauseAudio){
        delay(100);
        return;
    }



    if(audioFileFormat == AUDIOFILE_WAV){
        // - - - WAV - - -
        bytesRead = audioFile.stream.read((uint8_t*)audioBuf, BUFF_SIZE);
        if(bytesRead == 0){
            app.isPlaying = false;
            delay(100);
            return;
        }
        samplesRead = bytesRead / sizeof(int16_t);
    
    }
    
    else if(audioFileFormat == AUDIOFILE_MP3){
        // - - - MP3 - - -
        bytesRead = mp3Stream->readBytes((uint8_t*)audioBuf, BUFF_SIZE);
        if(bytesRead == 0){
            app.isPlaying = false;
            delay(100);
            return;
        }
        samplesRead = bytesRead / (helixDecoder.audioInfo().bits_per_sample / 8);

        if(helixDecoder.audioInfo().sample_rate != audioFile.sample_rate){
            audioFile.sample_rate = helixDecoder.audioInfo().sample_rate;
            i2s_detach();
            i2s_attach(BUFF_SIZE, audioFile.sample_rate);
            Reverb_Juno_release_all(&revL, &revR, &junoL, &junoR);
            Reverb_Juno_allocate_all(audioFile.sample_rate, &revL, &revR, &junoL, &junoR);
        }
    }



    for( outIndex = 0; outIndex < samplesRead; outIndex+=2 ){ // do i+1 instead of only i to make sure it's safe when bytesRead is odd (no need)
        left.applyEQ( &audioBuf[outIndex],   &revL, &junoL);
        right.applyEQ(&audioBuf[outIndex+1], &revR, &junoR);



        // outBuf[outIndex++] = inBuf[i];
        // outBuf[outIndex++] = inBuf[i+1];
    }
    size_t bytesToSend = outIndex * sizeof(int16_t);
    i2s_write(I2S_NUM_0, audioBuf, bytesToSend, &bytesWritten, portMAX_DELAY); // use outIndex exclusively, as the outBuf ~becomes x2 of inBuf

    currentTime = millis();
    if(currentTime - previousTime >= 1000 && !isLyricsAvailable){
        progressBar();
        previousTime = currentTime;
    }
    
    if(isLyricsAvailable)
        lyricsFile.render(&audioFile);
}


void AudioStreamer::fastForwardAudio(size_t milliseconds){
    size_t bytesToSkip = (audioFile.sample_rate*2*milliseconds*sizeof(int16_t)) / 1000;   // divide by 1000 as it takes milliseconds input, dont divide the milliseconds by 1000.0 because floating divisions are CPU expensive
    size_t currentPos = audioFile.stream.position();

    if(currentPos + bytesToSkip >= audioFile.file_size)
        audioFile.stream.seek(audioFile.file_size - sizeof(int16_t));
    else
        audioFile.stream.seek(currentPos + bytesToSkip);
    
    Serial.printf("\nCurrent position: %dth byte\n", audioFile.stream.position());
}

void AudioStreamer::rewindAudio(size_t milliseconds){
    size_t bytesToRewind = (audioFile.sample_rate*2*milliseconds*sizeof(int16_t)) / 1000;   // divide by 1000 as it takes milliseconds input, dont divide the milliseconds by 1000.0 because floating divisions are CPU expensive
    size_t currentPos = audioFile.stream.position();;

    if(currentPos >= audioFile.header_size + bytesToRewind)
        audioFile.stream.seek(currentPos - bytesToRewind);
    else
        audioFile.stream.seek(audioFile.header_size);
    
    Serial.printf("\nCurrent position: %dth byte\n", audioFile.stream.position());
}

void AudioStreamer::progressBar(void){
    if(audioFile.data_size == 0) return;

    size_t currentPos     = audioFile.stream.position();
    size_t playedBytes    = currentPos > audioFile.header_size ? currentPos - audioFile.header_size : 0;
    size_t bytesPerSecond = audioFile.sample_rate * 2 * sizeof(int16_t);

    size_t progress      = playedBytes * 100    / audioFile.data_size;
    size_t totalSeconds  = audioFile.data_size  / bytesPerSecond;
    size_t currentSecond = playedBytes          / bytesPerSecond;

    Serial.printf("\r%3d%%", progress);
    Serial.printf(" [");
    for(int i = 0; i < 50; i++){
        if(i < progress/2)
            Serial.write('+');
        else
            Serial.write(' ');
    }
    Serial.printf("]\t%02u:%02u / %02u:%02u", currentSecond/60, currentSecond%60, totalSeconds/60, totalSeconds%60);
    Serial.flush();
}

void AudioStreamer::showINFO(void){
    Serial.printf("\nmstrGain: %1.2f bass: %1.1f  mid: %1.1f  tre: %1.1f     junoRate: %1.2f  junoDepth: %4.1f  junoMix: %1.2f     reverbMix: %1.2f  reverbFB: %1.2f\n", masterGain, bassGain, midGain, treGain, junoRate, junoDepth, junoMix, reverbMix, reverbFeedback);
}

AudioFileFormat AudioStreamer::checkFileFormat(std::string src){
    String tmp = src.c_str();

    if(tmp.endsWith(".mp3") || tmp.endsWith(".MP3")) return AUDIOFILE_MP3;
    if(tmp.endsWith(".wav") || tmp.endsWith(".WAV")) return AUDIOFILE_WAV;
    return AUDIOFILE_UNKNOWN;
}

void AudioStreamer::i2s_attach(uint32_t buffer_size, uint32_t sample_rate){
    i2s_config_t cfg = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = sample_rate,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = 0,
        .dma_buf_count = 8,
        .dma_buf_len = (int) buffer_size,
        .use_apll = false,
        .tx_desc_auto_clear = true,
    };
    i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);

    i2s_pin_config_t pin_cfg = {
        .bck_io_num = I2S_BCK,
        .ws_io_num = I2S_LRCK,
        .data_out_num = I2S_DOUT,
        .data_in_num = I2S_PIN_NO_CHANGE
    }; i2s_set_pin(I2S_NUM_0, &pin_cfg);

    i2s_zero_dma_buffer(I2S_NUM_0);
}

void AudioStreamer::i2s_detach(void){
    i2s_driver_uninstall(I2S_NUM_0);
}



/*
    Simple audio streaming Mono/Stereo without Oversampling:
        uint8_t buffer[BUFFER_SIZE:1024]; 

        uint32_t bytesWritten = 0;
        uint32_t bytesRead = audioFile.read(buffer, BUFFER_SIZE);
        if(bytesRead == 0)  break;
        i2s_write(I2S_NUM_0, buffer, bytesRead, &bytesWritten, portMAX_DELAY);
         * Use >bytesRead< instead of direct >buffer< as the actualy bytesRead
         * becomes less than buffer size at the very end of the file.
        
    Audio streaming Mono with Oversampling:
        uint8_t inBuf[BUFFER_SIZE:1024];
        uint8_t outBuf[BUFFER_SIZE * 2: 1024 * 2: 2048];

        uint32_t outIndex = 0;
        uint32_t bytesRead = audioFile.read(inBuf, BUFFER_SIZE);
        if(bytesRead == 0)  break;
        for(uint32_t i = 0; i < bytesRead; i++){
            outBuf[outIndex++] = inBuf[i]; // original
            outBuf[outIndex++] = inBuf[i]; // duplicate
        }
        i2s_write(I2S_NUM_0, outBuf, outIndex, &bytesWritten, portMAX_DELAY); // use outIndex exclusively, as the outBuf becomes x2 of inBuf
*/
