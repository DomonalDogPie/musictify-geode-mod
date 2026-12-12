#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>
#include <optional>

struct TrackInfo {
    std::string path;
    std::string name;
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

    std::optional<TrackInfo> currentTrack() const;

private:
    MusicManager() = default;
    void ensureIndex();
    std::string displayNameFor(std::filesystem::path const& p) const;
    bool playFile(std::string const& path);

    std::vector<TrackInfo> m_tracks;
    int m_index = 0;
    bool m_playing = false;
    std::string m_status;
    // Keep our own channel separate from GD's music? We'll use FMODAudioEngine's system to play a sound.
    FMOD::Channel* m_channel = nullptr;
    FMOD::Sound* m_sound = nullptr;
};
