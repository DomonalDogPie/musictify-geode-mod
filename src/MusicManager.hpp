#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>
#include <optional>
#include <cstdint>

struct TrackInfo {
    std::string path;
    std::string name;
    std::int64_t addedAt = 0; // Unix timestamp, seconds
};

class MusicManager {
public:
    static MusicManager& get();

    void load();
    void save();

    std::vector<TrackInfo> const& tracks() const { return m_tracks; }
    int currentIndex() const { return m_index; }
    bool isPlaying() const { return m_playing; }
    std::string statusMessage() const { return m_status; }
    void setStatus(std::string const& s) { m_status = s; }

    bool addTrack(std::filesystem::path const& path);
    void removeTrack(int index);

    bool playIndex(int index);
    void selectIndex(int index); // select without playing
    bool play();
    void stop(); // stop/pause playback
    void togglePlayStop();
    void next();
    void prev();
    void enforcePlaying(); // keep GD music paused while custom track is active
    void setPlaybackSpeed(float multiplier);
    void setVolume(float volume);
    float playbackSpeed() const { return m_speed; }
    float volume() const { return m_volume; }

    std::optional<TrackInfo> currentTrack() const;

private:
    MusicManager() = default;
    void ensureIndex();
    std::string displayNameFor(std::filesystem::path const& p) const;
    bool playFile(std::string const& path);
    void releaseAudio(bool resumeGameMusic = true);

    std::vector<TrackInfo> m_tracks;
    int m_index = 0;
    bool m_playing = false;
    std::string m_status;
    FMOD::Channel* m_channel = nullptr;
    FMOD::Sound* m_sound = nullptr;
    float m_baseFrequency = 0.f;
    float m_speed = 1.f;
    float m_volume = 1.f;
};
