#pragma once
#include "synth.hpp"
#include <string>
#include <memory>
#include <windows.h>

namespace tide {
// All path handling is wide to support non-ASCII Windows account names.
enum class LoadResult { Empty, Current, Backup, Damaged };
Language languageForWindowsUI(LANGID uiLanguage);
struct Storage {
    std::wstring dir;
    bool backupOnly = false;
    bool configure(bool portable);
    // Keep the UI preference separate from the v0.1.0 progress format.
    bool readLanguage(Language& language) const;
    bool saveLanguage(Language language) const;
    LoadResult load(Profile& profile);
    bool save(const Profile& profile);
};
class Audio {
  public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;
    bool start();
    void update(Game& g, bool active);
    void suspend(bool paused);
    void stop();

  private:
    struct Device;
    std::unique_ptr<Device> device;
};
struct Controller {
    Controller();
    ~Controller();
    Controller(const Controller&) = delete;
    Controller& operator=(const Controller&) = delete;
    void poll(Input& in, Game& g);
    void reset();

  private:
    HMODULE lib = nullptr;
    FARPROC state = nullptr;
    uint64_t scan = 0;
    uint32_t before = 0;
    int active = -1;
};
uint32_t keyMapping(unsigned vk);
} // namespace tide
