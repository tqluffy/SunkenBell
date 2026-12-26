#pragma once
#include <cstdint>

namespace tide {
enum class Language : uint8_t { Chinese, English };

// Hold both versions until draw time. Paused rooms, pending hints and journal
// entries can then change language without rebuilding game state or the world.
struct Text {
    const wchar_t* zh = L"";
    const wchar_t* en = L"";
    constexpr Text() = default;
    constexpr Text(const wchar_t* chinese, const wchar_t* english) : zh(chinese), en(english) {}
    constexpr const wchar_t* in(Language language) const { return language == Language::English ? en : zh; }
};

// Shared by pointer hit-testing, keyboard navigation and the options panel.
namespace option {
enum Row { LanguageRow, Volume, Brightness, Assist, Shake, Clock, FrameRate, Fullscreen, Controls, Return, Count };
constexpr int Top = 52, Height = 16;
} // namespace option
} // namespace tide
