#if !defined(_WIN32) && defined(PC_SDL)

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcOsSdl.hpp"

#include <SDL3/SDL.h>

#include <vector>

namespace
{
const int BYTES_PER_FRAME = 4;

SDL_AudioStream* outStream = 0;
PcOsAudioFillFn fillFn = 0;
unsigned int bufFrames = 0;
std::vector<short> buf;

void SDLCALL Feed(void*, SDL_AudioStream* stream, int needed, int)
{
    while (needed > 0)
    {
        fillFn(&buf[0], bufFrames);
        int bytes = (int)bufFrames * BYTES_PER_FRAME;
        SDL_PutAudioStreamData(stream, &buf[0], bytes);
        needed -= bytes;
    }
}
}

bool PcOsAudioOpen(unsigned int rate, unsigned int framesPerBuffer, PcOsAudioFillFn fill)
{
    if (outStream != 0)
        return true;
    if (!PcSdlInit(SDL_INIT_AUDIO))
    {
        printf("[pc] audio: SDL could not start its sound part: %s\n", SDL_GetError());
        return false;
    }
    fillFn = fill;
    bufFrames = framesPerBuffer;
    buf.assign(framesPerBuffer * 2, 0);

    char frames[16];
    snprintf(frames, sizeof(frames), "%u", framesPerBuffer);
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, frames);

    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = (int)rate;
    outStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, Feed, 0);
    if (outStream == 0)
    {
        printf("[pc] audio: SDL could not open the sound device: %s\n", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(outStream);
    return true;
}

#endif
