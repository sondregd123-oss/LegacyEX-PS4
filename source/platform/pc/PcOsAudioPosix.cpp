#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

#ifdef PC_PS4
// PS4 audio output: one main-port stream of 16-bit stereo. sceAudioOutOutput blocks until the
// port has room for the next buffer, so a thread fills and submits buffers in a loop, two
// buffers deep so one plays while the next is filled.
#include <orbis/AudioOut.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

namespace
{
const int kSystemUser = 0xFF; // SCE_USER_SERVICE_USER_ID_SYSTEM: the port follows the system's output

int s_port = -1;
unsigned int s_framesPerBuffer;
PcOsAudioFillFn s_fill;
short* s_buffers[2];

void* AudioThread(void*)
{
    PcOsSetCurrentThreadName("Audio output");
    for (unsigned int index = 0;; index ^= 1)
    {
        s_fill(s_buffers[index], s_framesPerBuffer);
        if (sceAudioOutOutput(s_port, s_buffers[index]) < 0)
        {
            printf("[ps4] audio: output failed; stopping sound\n");
            fflush(stdout);
            return 0;
        }
    }
}
}

bool PcOsAudioOpen(unsigned int rate, unsigned int framesPerBuffer, PcOsAudioFillFn fill)
{
    // The PS4 plays 48 kHz only, in buffers of 256 to 2048 frames in steps of 256.
    if (rate != 48000 || framesPerBuffer < 256 || framesPerBuffer > 2048 || framesPerBuffer % 256 != 0)
    {
        printf("[ps4] audio: %u Hz / %u frames is not a format the PS4 plays\n", rate, framesPerBuffer);
        return false;
    }
    sceAudioOutInit(); // fails harmlessly when already initialised
    s_port = sceAudioOutOpen(kSystemUser, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, framesPerBuffer, rate,
                             ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    if (s_port < 0)
    {
        printf("[ps4] audio: cannot open the audio port (0x%08x)\n", static_cast<unsigned int>(s_port));
        fflush(stdout);
        return false;
    }
    s_fill = fill;
    s_framesPerBuffer = framesPerBuffer;
    for (int i = 0; i < 2; ++i)
    {
        s_buffers[i] = new short[framesPerBuffer * 2];
        memset(s_buffers[i], 0, framesPerBuffer * 4);
    }
    pthread_t thread;
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, 256 * 1024);
    const bool started = pthread_create(&thread, &attributes, AudioThread, 0) == 0;
    pthread_attr_destroy(&attributes);
    if (started)
        pthread_detach(thread);
    return started;
}

#else

bool PcOsAudioOpen(unsigned int, unsigned int, PcOsAudioFillFn)
{
    return false;
}

#endif

#endif
