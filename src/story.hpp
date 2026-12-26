#pragma once
#include "world.hpp"

namespace tide {
struct Line {
    const wchar_t* who = L"";
    const wchar_t* a = L"";
    const wchar_t* b = L"";
};
struct Script {
    Line pages[6]{};
    int count = 0;
    void add(const wchar_t* who, const wchar_t* a, const wchar_t* b = L"") {
        if (count < 6)
            pages[count++] = {who, a, b};
    }
};
extern const Line Memories[MemoryCount];
extern const Line Notes[17];
extern const wchar_t* const EndingNames[4];
extern const wchar_t* const ItemNames[];
extern const wchar_t* const StoryTitles[];
Script newGameStory();
Script postStory(int stage);
Script foundStory(Object type, int id, int count);
Script finishStory(int which);
Script arenaStory(int boss, bool won);
Script recalledStory(int id);
const wchar_t* objective(uint32_t flags, int room);
const wchar_t* requirement(uint32_t need, uint32_t have);
} // namespace tide
