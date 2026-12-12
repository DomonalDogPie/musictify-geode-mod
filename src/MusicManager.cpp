#include "MusicManager.hpp"
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <ctime>
#include <fmt/format.h>

using namespace geode::prelude;

static std::string jsonPath() {
    return (Mod::get()->getSaveDir() / "playlist.json").string();
}

MusicManager& MusicManager::get() {
    static MusicManager inst;
    return inst;
}

void MusicManager::load() {
    m_tracks.clear();
    m_index = 0;
    auto path = jsonPath();
    if (!std::filesystem::exists(path)) return;

    auto dataRes = file::readString(path);
    if (!dataRes) return;

    auto parsed = matjson::parse(dataRes.unwrap());
    if (!parsed.isOk()) return;
    auto root = parsed.unwrap();
    if (!root.isObject()) return;

    bool needsSave = false;
    if (root.contains("tracks") && root["tracks"].isArray()) {
        auto arrOpt = root["tracks"].asArray();
        if (arrOpt.isOk()) {
            for (auto const& t : arrOpt.unwrap()) {
                if (!t.isObject()) continue;
                TrackInfo ti;
                if (t.contains("path")) {
                    auto p = t["path"].asString();
                    if (p.isOk()) ti.path = p.unwrap();
                }
                if (t.contains("name")) {
                    auto n = t["name"].asString();
                    if (n.isOk()) ti.name = n.unwrap();
                }
                if (t.contains("addedAt")) {
                    auto added = t["addedAt"].asInt();
                    if (added.isOk()) ti.addedAt = added.unwrap();
                }
                if (ti.path.empty()) continue;
                if (ti.name.empty()) ti.name = std::filesystem::path(ti.path).filename().string();
                if (ti.addedAt <= 0) {
                    // Older playlists had no import timestamp; preserve them with a migration timestamp.
                    ti.addedAt = static_cast<std::int64_t>(std::time(nullptr));
                    needsSave = true;
                }
                m_tracks.push_back(ti);
            }
        }
    }
    // Keep the newest 100 entries if an older playlist exceeds the cap.
    size_t removedCount = 0;
    if (m_tracks.size() > 100) {
        removedCount = m_tracks.size() - 100;
        m_tracks.erase(m_tracks.begin(), m_tracks.begin() + static_cast<std::ptrdiff_t>(removedCount));
        needsSave = true;
    }
    if (root.contains("index")) {
        auto idx = root["index"].asInt();
        if (idx.isOk()) m_index = static_cast<int>(idx.unwrap());
    }
    if (removedCount > 0) m_index = std::max(0, m_index - static_cast<int>(removedCount));
    ensureIndex();
    if (needsSave) save();
}

void MusicManager::save() {
    matjson::Value root = matjson::makeObject({});
    matjson::Value arr = matjson::Value::array();
    for (auto const& t : m_tracks) {
        auto o = matjson::makeObject({});
        o["path"] = t.path;
        o["name"] = t.name;
        o["addedAt"] = t.addedAt;
        arr.push(o);
    }
    root["tracks"] = arr;
    root["index"] = m_index;

    auto path = jsonPath();
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    (void)file::writeString(path, root.dump());
}

std::string MusicManager::displayNameFor(std::filesystem::path const& p) const {
    return p.filename().string();
}

void MusicManager::ensureIndex() {
    if (m_tracks.empty()) { m_index = 0; return; }
    if (m_index < 0) m_index = 0;
    if (m_index >= static_cast<int>(m_tracks.size())) m_index = static_cast<int>(m_tracks.size()) - 1;
}

bool MusicManager::addTrack(std::filesystem::path const& path) {
    if (m_tracks.size() >= 100) {
        m_status = "Playlist is full (max 100 tracks).";
        return false;
    }
    std::error_code ec;
    auto p = std::filesystem::absolute(path, ec);
    std::string ps = ec ? path.string() : p.string();
    for (auto const& t : m_tracks) {
        if (t.path == ps) {
            m_status = "Track already in playlist.";
            return false;
        }
    }
    TrackInfo ti;
    ti.path = ps;
    ti.addedAt = static_cast<std::int64_t>(std::time(nullptr));
    if (ps.empty()) ti.name = displayNameFor(path);
    else ti.name = displayNameFor(std::filesystem::path(ps));
    m_tracks.push_back(ti);
    if (m_tracks.size() == 1) m_index = 0;
    save();
    m_status = "Added: " + ti.name;
    return true;
}

void MusicManager::releaseAudio(bool resumeGameMusic) {
    if (m_channel) {
        m_channel->stop();
        m_channel = nullptr;
    }
    if (m_sound) {
        m_sound->release();
        m_sound = nullptr;
    }
    m_baseFrequency = 0.f;
    m_playing = false;

    if (resumeGameMusic) {
        auto* engine = FMODAudioEngine::sharedEngine();
        if (engine) engine->resumeAllMusic();
    }
}

void MusicManager::removeTrack(int index) {
    if (index < 0 || index >= static_cast<int>(m_tracks.size())) return;
    bool wasCurrent = (index == m_index);
    if (wasCurrent) releaseAudio(true);

    m_tracks.erase(m_tracks.begin() + index);
    if (m_tracks.empty()) {
        m_index = 0;
    } else if (wasCurrent) {
        if (m_index >= static_cast<int>(m_tracks.size())) {
            m_index = static_cast<int>(m_tracks.size()) - 1;
        }
    } else if (index < m_index) {
        m_index -= 1;
    }
    save();
}

std::optional<TrackInfo> MusicManager::currentTrack() const {
    if (m_tracks.empty()) return std::nullopt;
    if (m_index < 0 || m_index >= static_cast<int>(m_tracks.size())) return std::nullopt;
    return m_tracks[m_index];
}

bool MusicManager::playFile(std::string const& path) {
    if (m_channel) {
        m_channel->stop();
        m_channel = nullptr;
    }
    if (m_sound) {
        m_sound->release();
        m_sound = nullptr;
    }

    auto* engine = FMODAudioEngine::sharedEngine();
    auto failPlayback = [&](std::string const& message) {
        if (engine) engine->resumeAllMusic();
        m_playing = false;
        m_status = message;
        return false;
    };

    if (!engine || !engine->m_system) {
        m_playing = false;
        m_status = "Audio engine not available.";
        return false;
    }

    std::error_code ec;
    if (!std::filesystem::exists(path, ec) || ec) {
        return failPlayback("File not found.");
    }

    FMOD::Sound* sound = nullptr;
    auto result = engine->m_system->createSound(path.c_str(), FMOD_DEFAULT | FMOD_LOOP_NORMAL, nullptr, &sound);
    if (result != FMOD_OK || !sound) {
        return failPlayback("Could not load audio file (unsupported format?).");
    }

    FMOD::Channel* channel = nullptr;
    result = engine->m_system->playSound(sound, nullptr, false, &channel);
    if (result != FMOD_OK || !channel) {
        sound->release();
        return failPlayback("Could not play audio file.");
    }

    m_sound = sound;
    m_channel = channel;

    float baseFrequency = 0.f;
    if (channel->getFrequency(&baseFrequency) == FMOD_OK && baseFrequency > 0.f) {
        m_baseFrequency = baseFrequency;
    } else {
        m_baseFrequency = 48000.f;
    }
    channel->setVolume(m_volume);

    auto name = std::filesystem::path(path).filename().string();
    if (m_speed <= 0.001f) {
        // A zero speed is a real pause: restore the game's music and let the
        // Play button resume only after the user chooses a positive speed.
        channel->setPaused(true);
        engine->resumeAllMusic();
        m_playing = false;
        m_status = "Paused at 0.0x: " + name;
        return true;
    }

    engine->pauseAllMusic(true);
    channel->setFrequency(m_baseFrequency * m_speed);
    channel->setPaused(false);
    m_playing = true;
    m_status = "Playing: " + name;
    return true;
}

bool MusicManager::playIndex(int index) {
    if (index < 0 || index >= static_cast<int>(m_tracks.size())) return false;
    m_index = index;
    save();
    return playFile(m_tracks[m_index].path);
}

void MusicManager::selectIndex(int index) {
    if (index < 0 || index >= static_cast<int>(m_tracks.size())) return;
    if (index != m_index && (m_channel || m_sound)) {
        // A paused channel belongs to the old selection; discard it so Play
        // cannot accidentally resume a different song than the selected row.
        releaseAudio(true);
    }
    m_index = index;
    save();
    m_status = "Selected: " + m_tracks[m_index].name;
}

bool MusicManager::play() {
    auto t = currentTrack();
    if (!t) {
        m_status = "No tracks. Use Files to import music.";
        m_playing = false;
        return false;
    }
    // Resume a paused channel when the selected speed is audible.
    if (m_channel && m_sound && !m_playing) {
        if (m_speed <= 0.001f) {
            m_status = "Speed is 0.0x. Choose a speed above 0.0x to resume.";
            return false;
        }
        bool paused = false;
        if (m_channel->getPaused(&paused) == FMOD_OK && paused) {
            if (m_baseFrequency > 0.f) m_channel->setFrequency(m_baseFrequency * m_speed);
            m_channel->setPaused(false);
            auto* engine = FMODAudioEngine::sharedEngine();
            if (engine) engine->pauseAllMusic(true);
            m_playing = true;
            m_status = "Playing: " + t->name;
            return true;
        }
    }
    return playFile(t->path);
}

void MusicManager::stop() {
    if (m_channel) {
        m_channel->setPaused(true);
    }
    auto* engine = FMODAudioEngine::sharedEngine();
    if (engine) {
        engine->resumeAllMusic();
    }
    m_playing = false;
    auto t = currentTrack();
    if (t) m_status = "Stopped: " + t->name;
    else m_status = "Stopped.";
}

void MusicManager::togglePlayStop() {
    if (m_playing) stop();
    else play();
}

void MusicManager::next() {
    if (m_tracks.empty()) return;
    bool wasPlaying = m_playing;
    m_index = (m_index + 1) % static_cast<int>(m_tracks.size());
    save();
    if (wasPlaying) {
        playFile(m_tracks[m_index].path);
    } else {
        if (m_channel || m_sound) releaseAudio(true);
        m_status = "Selected: " + m_tracks[m_index].name;
    }
}

void MusicManager::prev() {
    if (m_tracks.empty()) return;
    bool wasPlaying = m_playing;
    m_index = (m_index - 1 + static_cast<int>(m_tracks.size())) % static_cast<int>(m_tracks.size());
    save();
    if (wasPlaying) {
        playFile(m_tracks[m_index].path);
    } else {
        if (m_channel || m_sound) releaseAudio(true);
        m_status = "Selected: " + m_tracks[m_index].name;
    }
}

void MusicManager::setPlaybackSpeed(float multiplier) {
    m_speed = std::clamp(multiplier, 0.f, 2.f);
    if (!m_channel) return;

    if (m_speed <= 0.001f) {
        m_channel->setPaused(true);
        auto* engine = FMODAudioEngine::sharedEngine();
        if (engine) engine->resumeAllMusic();
        m_playing = false;
        m_status = "Playback speed: 0.0x (paused)";
        return;
    }

    if (m_baseFrequency > 0.f) m_channel->setFrequency(m_baseFrequency * m_speed);
    if (m_playing) {
        auto* engine = FMODAudioEngine::sharedEngine();
        if (engine) engine->pauseAllMusic(true);
        m_channel->setPaused(false);
    }
    m_status = fmt::format("Playback speed: {:.1f}x", m_speed);
}

void MusicManager::setVolume(float volume) {
    m_volume = std::clamp(volume, 0.f, 1.f);
    if (m_channel) m_channel->setVolume(m_volume);
    m_status = fmt::format("Volume: {}%", static_cast<int>(m_volume * 100.f + 0.5f));
}

void MusicManager::enforcePlaying() {
    if (!m_playing || m_speed <= 0.001f) return;
    auto* engine = FMODAudioEngine::sharedEngine();
    if (engine) {
        engine->pauseAllMusic(true);
    }
    if (m_channel) {
        bool paused = false;
        if (m_channel->getPaused(&paused) == FMOD_OK && paused) {
            m_channel->setPaused(false);
        }
    }
}
