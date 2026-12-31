#include "Jukebox.hpp"
#include "Web.hpp"
#include <algorithm>
#include <cmath>
#include <exception>
#include <fstream>
#include <iterator>
namespace arena {
namespace {
constexpr float fadeIn = .4f, fadeOut = 1.1f; // Seconds. A boss should strike at once.
const std::string silence;
float approach(float from, float to, float step) { return from < to ? std::min(to, from + step) : std::max(to, from - step); }
} // namespace

Jukebox::Voice::~Voice() {
    if (IsMusicValid(stream)) UnloadMusicStream(stream);
}

Jukebox::Jukebox(const std::filesystem::path &list, std::filesystem::path tracks, bool device) : folder(std::move(tracks)) {
    if (device) {
        InitAudioDevice();
        ready = IsAudioDeviceReady();
        // About 0.7 s in two halves, so that a slow frame does not leave a gap.
        if (ready) SetAudioStreamBufferSizeDefault(16384);
    }
    try {
        score.emplace(list);
    } catch (const std::exception &e) {
        TraceLog(LOG_WARNING, "MUSIC: %s", e.what());
    }
}

Jukebox::~Jukebox() {
    voices.clear();
    if (ready) CloseAudioDevice();
}

std::unique_ptr<Jukebox::Voice> Jukebox::open(const std::string &key) {
    const auto &track = score->tracks().at(key);
    auto voice = std::make_unique<Voice>();
    voice->key = key;
    voice->gain = track.gain;
    // Read here rather than by raylib, whose paths are not Unicode on Windows.
    std::ifstream in(folder / track.file, std::ios::binary);
    voice->bytes.assign(std::istreambuf_iterator<char>(in), {});
    if (!voice->bytes.empty())
        voice->stream = LoadMusicStreamFromMemory(".ogg", voice->bytes.data(), int(voice->bytes.size()));
    if (IsMusicValid(voice->stream)) return voice;
    TraceLog(LOG_WARNING, "MUSIC: Cannot play %s", track.file.c_str());
    return nullptr;
}

void Jukebox::update(const Run &r, bool front, float wanted, float dt) {
    if (!sounding()) return;
    dt = std::min(dt, .1f);
    volume = volume < 0 ? wanted : approach(volume, wanted, dt / .5f);
    const auto &key = score->pick(r, front);
    auto here = [&] { return std::any_of(voices.begin(), voices.end(), [&](const auto &v) { return v->key == key; }); };
    if (!broken.contains(key) && !here() && web::fetch(folder / score->tracks().at(key).file) != web::Fetch::Loading) {
        if (auto voice = open(key)) {
            SetMusicVolume(voice->stream, 0);
            PlayMusicStream(voice->stream);
            voices.push_back(std::move(voice));
        } else
            broken.insert(key);
    }
    const std::string lead = here() ? key : playing(); // The old track plays on while the new one is missing.
    for (auto &v : voices) {
        const bool on = v->key == lead;
        v->level = approach(v->level, on ? 1.f : 0.f, dt / (on ? fadeIn : fadeOut));
        SetMusicVolume(v->stream, v->level * v->gain * volume);
        UpdateMusicStream(v->stream);
    }
    std::erase_if(voices, [&](const auto &v) { return v->key != lead && v->level <= 0; });
}

const std::string &Jukebox::playing() const {
    const auto loudest = std::max_element(voices.begin(), voices.end(),
                                          [](const auto &a, const auto &b) { return a->level < b->level; });
    return loudest == voices.end() ? silence : (*loudest)->key;
}

float Jukebox::heard() const {
    for (const auto &v : voices)
        if (v->key == playing()) return GetMusicTimePlayed(v->stream);
    return 0;
}
} // namespace arena
