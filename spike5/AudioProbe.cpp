#include "pch.h"

#include "AudioProbe.h"
#include "Logger.h"

#include <AL/al.h>
#include <AL/alc.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {

std::string safe(const char* value) {
    return value ? std::string(value) : std::string("(null)");
}

std::string alError() {
    const ALenum error = alGetError();
    if (error == AL_NO_ERROR) return {};
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "0x%x", static_cast<unsigned>(error));
    return buffer;
}

std::string alcError(ALCdevice* device) {
    const ALCenum error = alcGetError(device);
    if (error == ALC_NO_ERROR) return {};
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "0x%x", static_cast<unsigned>(error));
    return buffer;
}

struct Result {
    std::wstring directory;
    std::vector<std::pair<std::string, std::string>> values;

    void set(const std::string& key, const std::string& value, bool log = true) {
        bool found = false;
        for (auto& item : values) {
            if (item.first == key) {
                item.second = value;
                found = true;
                break;
            }
        }
        if (!found) values.emplace_back(key, value);
        if (log) LOG("[audio] %s=%s", key.c_str(), value.c_str());
    }

    std::string get(const std::string& key) const {
        for (const auto& item : values) {
            if (item.first == key) return item.second;
        }
        return "UNKNOWN";
    }

    void write(bool ended) {
        if (directory.empty()) return;
        std::string text = "SCUWPP-AUDIO-START\n";
        for (auto item : values) {
            std::replace(item.second.begin(), item.second.end(), '\n', ' ');
            std::replace(item.second.begin(), item.second.end(), '\r', ' ');
            text += item.first + "=" + item.second + "\n";
        }
        if (ended) text += "SCUWPP-AUDIO-END\n";
        const std::wstring path = directory + L"\\scuwpp-audio-result.txt";
        const HANDLE file = ::CreateFile2(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            LOGERR("[audio] CreateFile2(scuwpp-audio-result.txt)");
            return;
        }
        DWORD written = 0;
        const BOOL ok = ::WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
        if (!ok || written != text.size()) LOGERR("[audio] WriteFile(scuwpp-audio-result.txt)");
        ::FlushFileBuffers(file);
        ::CloseHandle(file);
    }
};

const char* sourceState(ALint state) {
    switch (state) {
        case AL_INITIAL: return "INITIAL";
        case AL_PLAYING: return "PLAYING";
        case AL_PAUSED: return "PAUSED";
        case AL_STOPPED: return "STOPPED";
        default: return "UNKNOWN";
    }
}

}

void runAudioProbe(const std::wstring& localState) {
    Result result;
    result.directory = localState;
    result.set("DEVICE", "NOT_TESTED");
    result.set("CONTEXT", "NOT_TESTED");
    result.set("TONE_API", "NOT_TESTED");
    result.set("AUDIBLE", "NOT_VERIFIED");
    result.write(false);

    ::SetEnvironmentVariableW(L"ALSOFT_LOGLEVEL", L"4");
    ::SetEnvironmentVariableW(L"ALSOFT_DRIVERS", L"wasapi");
    result.set("DRIVER_OVERRIDE", "wasapi");
    ALCdevice* device = nullptr;
    ALCcontext* context = nullptr;
    ALuint buffer = 0;
    ALuint source = 0;
    bool contextCurrent = false;
    bool observedPlaying = false;
    ALint lastState = AL_INITIAL;

    do {
        device = alcOpenDevice(nullptr);
        if (!device) {
            result.set("DEVICE", "FAIL alcOpenDevice");
            break;
        }
        result.set("DEVICE", "PASS");
        result.set("DEVICE_NAME", safe(alcGetString(device, ALC_DEVICE_SPECIFIER)));
        const std::string deviceError = alcError(device);
        if (!deviceError.empty()) {
            result.set("DEVICE", "FAIL " + deviceError);
            break;
        }
        result.write(false);

        context = alcCreateContext(device, nullptr);
        if (!context) {
            result.set("CONTEXT", "FAIL alcCreateContext " + alcError(device));
            break;
        }
        if (!alcMakeContextCurrent(context)) {
            result.set("CONTEXT", "FAIL alcMakeContextCurrent " + alcError(device));
            break;
        }
        contextCurrent = true;
        result.set("CONTEXT", "PASS");
        result.set("OPENAL_RENDERER", safe(alGetString(AL_RENDERER)));
        result.set("OPENAL_VENDOR", safe(alGetString(AL_VENDOR)));
        result.set("OPENAL_VERSION", safe(alGetString(AL_VERSION)));
        result.write(false);

        constexpr ALsizei sampleRate = 44100;
        constexpr ALsizei sampleCount = sampleRate * 3;
        constexpr double pi = 3.14159265358979323846;
        std::vector<ALshort> samples(static_cast<size_t>(sampleCount));
        for (ALsizei i = 0; i < sampleCount; ++i) {
            const double time = static_cast<double>(i) / sampleRate;
            const double remaining = static_cast<double>(sampleCount - i) / sampleRate;
            const double fade = std::min(1.0, std::min(time / 0.05, remaining / 0.05));
            samples[static_cast<size_t>(i)] = static_cast<ALshort>(std::lround(
                0.20 * 32767.0 * fade * std::sin(2.0 * pi * 440.0 * time)));
        }

        alGetError();
        alGenBuffers(1, &buffer);
        std::string error = alError();
        if (error.empty() && buffer) {
            alBufferData(buffer, AL_FORMAT_MONO16, samples.data(),
                static_cast<ALsizei>(samples.size() * sizeof(samples[0])), sampleRate);
            error = alError();
        }
        if (error.empty() && buffer) {
            alGenSources(1, &source);
            error = alError();
        }
        if (error.empty() && source) {
            alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
            alSourcePlay(source);
            error = alError();
        }
        if (!error.empty() || !buffer || !source) {
            result.set("TONE_API", "FAIL " + error);
            break;
        }

        result.set("TONE_API", "STARTED");
        result.set("TONE_FORMAT", "440 Hz mono S16 44100 Hz 3 seconds with fade");
        result.write(false);
        for (int i = 0; i < 20; ++i) {
            ::Sleep(250);
            alGetSourcei(source, AL_SOURCE_STATE, &lastState);
            error = alError();
            if (!error.empty()) {
                result.set("TONE_API", "FAIL " + error);
                break;
            }
            if (lastState == AL_PLAYING) observedPlaying = true;
            if (i == 0 || i == 4 || i == 12 || i == 19) {
                LOG("[audio] source state=%s (%d)", sourceState(lastState), static_cast<int>(lastState));
                result.set("SOURCE_STATE", sourceState(lastState));
                result.write(false);
            }
        }
        if (result.get("TONE_API").rfind("FAIL", 0) != 0) {
            result.set("TONE_API", observedPlaying ? "PASS" : "FAIL no AL_PLAYING state");
        }
    } while (false);

    if (source) {
        alSourceStop(source);
        alDeleteSources(1, &source);
    }
    if (buffer) alDeleteBuffers(1, &buffer);
    if (contextCurrent) alcMakeContextCurrent(nullptr);
    if (context) alcDestroyContext(context);
    if (device) alcCloseDevice(device);

    result.set("SOURCE_STATE_FINAL", sourceState(lastState));
    result.set("AUDIBLE", "NOT_VERIFIED");
    char marker[512];
    std::snprintf(marker, sizeof(marker),
        "=== SCUWPP Spike 5 audio end: device=%s context=%s api=%s audible=NOT_VERIFIED (isolated OpenAL WASAPI probe) ===",
        result.get("DEVICE").c_str(), result.get("CONTEXT").c_str(), result.get("TONE_API").c_str());
    result.set("FINAL_MARKER", marker);
    result.write(true);
    LOG("%s", marker);
}
