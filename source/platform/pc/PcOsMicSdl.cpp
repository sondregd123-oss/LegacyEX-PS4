#if !defined(_WIN32) && defined(PC_SDL)

#include "platform/pc/PcOs.hpp"
#include "platform/pc/PcOsSdl.hpp"

#include <SDL3/SDL.h>

#include <string.h>

namespace
{
const char MONITOR_PREFIX[] = "Monitor of ";
const int CHUNK_SAMPLES = 960;

SDL_AudioStream* micStream = 0;
PcOsMicDeliverFn deliverFn = 0;

bool MicReady()
{
    return PcSdlHasWindow() && PcSdlInit(SDL_INIT_AUDIO);
}

bool RecordsSoundOutput(const char* name)
{
    return strncmp(name, MONITOR_PREFIX, sizeof(MONITOR_PREFIX) - 1) == 0;
}

void SDLCALL Recorded(void*, SDL_AudioStream* stream, int, int)
{
    float samples[CHUNK_SAMPLES];
    for (;;)
    {
        int bytes = SDL_GetAudioStreamData(stream, samples, sizeof(samples));
        if (bytes <= 0)
            break;
        deliverFn(samples, (unsigned int)(bytes / sizeof(float)));
    }
}
}

void PcOsMicListDevices(std::vector<PcOsMicDevice>* devices)
{
    devices->clear();
    if (!MicReady())
        return;
    int n = 0;
    SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&n);
    if (ids == 0)
        return;
    for (int i = 0; i < n; i++)
    {
        const char* name = SDL_GetAudioDeviceName(ids[i]);
        if (name == 0 || name[0] == 0)
            continue;
        if (RecordsSoundOutput(name))
        {
            printf("[pc] voice: not listing \"%s\" (it records the computer's sound output)\n", name);
            continue;
        }
        PcOsMicDevice dev;
        dev.id = name;
        dev.name = name;
        devices->push_back(dev);
    }
    SDL_free(ids);
}

bool PcOsMicOpen(const std::string& id, unsigned int rate, PcOsMicDeliverFn deliver, std::string* openedName)
{
    PcOsMicClose();
    if (!MicReady())
        return false;

    SDL_AudioDeviceID device = SDL_AUDIO_DEVICE_DEFAULT_RECORDING;
    if (!id.empty())
    {
        device = 0;
        int n = 0;
        SDL_AudioDeviceID* ids = SDL_GetAudioRecordingDevices(&n);
        for (int i = 0; ids != 0 && i < n && device == 0; i++)
        {
            const char* name = SDL_GetAudioDeviceName(ids[i]);
            if (name != 0 && id == name)
                device = ids[i];
        }
        SDL_free(ids);
        if (device == 0)
            return false;
    }

    SDL_AudioSpec spec;
    spec.format = SDL_AUDIO_F32;
    spec.channels = 1;
    spec.freq = (int)rate;
    deliverFn = deliver;
    micStream = SDL_OpenAudioDeviceStream(device, &spec, Recorded, 0);
    if (micStream == 0)
    {
        printf("[pc] voice: SDL could not open the microphone: %s\n", SDL_GetError());
        return false;
    }
    if (openedName != 0)
    {
        const char* name = SDL_GetAudioDeviceName(SDL_GetAudioStreamDevice(micStream));
        *openedName = id.empty() ? "Default" : id;
        if (id.empty() && name != 0 && name[0] != 0)
            *openedName = name;
    }
    SDL_ResumeAudioStreamDevice(micStream);
    return true;
}

void PcOsMicClose()
{
    if (micStream == 0)
        return;
    SDL_DestroyAudioStream(micStream);
    micStream = 0;
}

#endif
