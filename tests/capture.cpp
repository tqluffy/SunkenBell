// Export actual game frames from a standard controller tape for QA and a
// short spoiler-free preview. This executable isn't part of the game.
#include "paint.hpp"
#include "platform.hpp"
#include "synth.hpp"
#include <cstdio>
#include <string>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <array>

using namespace tide;
namespace fs = std::filesystem;
namespace {
struct Reel {
    Renderer screen{};
    Game game{};
    Synth audio{};
    std::ofstream pixels, pcm;
    int frames = 0;
    int emitted = 0;
    std::array<int, RoomCount> ages{};
    explicit Reel(const fs::path& dir) {
        fs::create_directories(dir);
        pixels.open(dir / "frames.bgr0", std::ios::binary);
        pcm.open(dir / "sound.s16le", std::ios::binary);
        if (!pixels || !pcm)
            throw std::runtime_error("Unable to write the preview");
        game.init({}, 261226, 12122);
    }
    void output(Game& shown, int opacity = 255, int mouseX = -1, int mouseY = -1) {
        for (auto& s : shown.sounds)
            audio.trigger(s);
        shown.sounds.n = 0;
        screen.draw(shown);
        // The native HCURSOR is composited by Windows after presentation.
        // Reuse its exact pixels in this offscreen recording.
        if (mouseX >= 0)
            for (int y = 0; y < CursorSize; y++)
                for (int x = 0; x < CursorSize; x++) {
                    auto pixel = cursorPixel(x, y, true);
                    if (pixel)
                        screen.image.dot(mouseX + x, mouseY + y, pixel & 0xffffff);
                }
        if (opacity != 255)
            screen.image.wash(0, 0, W, H, Black, 255 - opacity);
        pixels.write(reinterpret_cast<const char*>(screen.image.pix.data()), W * H * 4);
        int target = (frames + 1) * Synth::Rate / 60;
        int count = target - emitted;
        int16_t samples[1100]{};
        int zone = shown.isPlayView() ? int(shown.room().zone) : 0;
        audio.render(samples, count, zone, shown.fighting() ? .67f : 0.f, 8, false);
        if (opacity != 255)
            for (int i = 0; i < count * 2; i++)
                samples[i] = int16_t(samples[i] * opacity / 255);
        pcm.write(reinterpret_cast<char*>(samples), count * 4);
        frames++;
        emitted = target;
    }
    void linger(Game shown, int count) {
        for (int i = 0; i < count; i++) {
            output(shown, clampi(std::min(i + 1, count - i) * 21, 1, 255));
            shown.tick({});
            shown.tick({});
        }
    }
    void previewControls(Game shown) {
        for (int frame = 0; frame < 276; ++frame) {
            int x = 316, y = 187;
            if (frame < 48)
                y = 62 + frame * 125 / 47;
            if (frame >= 75) {
                float t = clampf((frame - 75) / 54.f, 0.f, 1.f);
                t = t * t * (3 - 2 * t);
                x = 316 - ir(t * 85);
                y = 187 - ir(t * 83);
            }
            uint32_t action = 0;
            if (frame <= 72 || (frame >= 75 && frame < 172))
                action = shown.pointer(x, y, frame == 72 || frame == 157);
            if (frame == 207)
                shown.captureButton('V', false);
            shown.tick({action, action});
            shown.tick({});
            output(shown, clampi(std::min(frame + 1, 276 - frame) * 22, 1, 255), frame >= 207 ? -1 : x, y);
        }
        if (shown.bindings.lookup('V') != Jump)
            throw std::runtime_error("Controls preview failed");
    }
    void run(const fs::path& tape) {
        std::ifstream input(tape, std::ios::binary);
        if (!input)
            throw std::runtime_error("Open replay failed");
        std::array<int, RoomCount> limits{};
        for (auto v : {std::pair<int, int>{0, 195},
                       {1, 156},
                       {4, 216},
                       {5, 164},
                       {7, 119},
                       {9, 224},
                       {15, 163},
                       {17, 99},
                       {19, 273},
                       {24, 155},
                       {27, 147},
                       {32, 308},
                       {35, 219}})
            limits[v.first] = v.second;
        linger(game, 166);
        bool opening = false, englishTitle = false, optionsShown[2]{};
        int ticks = 0;
        unsigned prev = 0, buttons;
        while (input.read(reinterpret_cast<char*>(&buttons), 4)) {
            game.tick({buttons, buttons & ~prev});
            prev = buttons;
            ticks++;
            if (game.mode == Mode::Options && !optionsShown[int(game.language)]) {
                optionsShown[int(game.language)] = true;
                linger(game, 85);
                if (game.english())
                    previewControls(game);
            }
            if (game.mode == Mode::Title && game.english() && !englishTitle) {
                englishTitle = true;
                linger(game, 108);
            }
            if (!opening && game.mode == Mode::Talk) {
                opening = true;
                linger(game, 183);
            }
            int id = game.room().id;
            if (game.mode == Mode::Playing && ages[id] < limits[id] && game.roomTime > .09f) {
                if (ticks % 2 == 0) {
                    int alpha = clampi((limits[id] - ages[id]) * 25, 0, 255);
                    output(game, alpha);
                    ages[id]++;
                }
            } else
                game.sounds.n = 0;
        }
        if (!opening || game.data.endings != 7 || !game.data.post || game.mode != Mode::Title)
            throw std::runtime_error("Need a complete story replay");
        // Show the actual author screen and return to the title.
        game.tick({Up, Up});
        game.tick({});
        game.tick({Up, Up});
        game.tick({});
        if (game.cursor != 5)
            throw std::runtime_error("Title menu mismatch");
        game.tick({Use, Use});
        if (game.mode != Mode::About)
            throw std::runtime_error("About screen not reached");
        game.tick({Up, Up});
        game.tick({});
        if (game.cursor != 2)
            throw std::runtime_error("GitHub row not selected");
        linger(game, 175);
        game.tick({Back, Back});
        game.tick({});
        game.tick({Down, Down});
        game.tick({});
        game.tick({Down, Down});
        game.tick({});
        linger(game, 135);
        if (!pixels || !pcm)
            throw std::runtime_error("Capture write failed");
        std::printf("%d frames at 60 Hz, %d stereo samples at %d Hz, %.3f seconds.\n", frames, emitted,
                    Synth::Rate, frames / 60.);
    }
};
void help() {
    std::puts("tide_capture - render a preview from a verified full story controller tape\n"
              "Usage: tide_capture --preview TAPE DIRECTORY | -h | --help\n"
              "TAPE must come from tide_route --verify --save. DIRECTORY will contain frames.bgr0\n"
              "(480x270 60 FPS) and sound.s16le (32 kHz stereo). Requires about 1.5 GB free.\n"
              "Record a story tape with --english to include language switching and English captions.\n"
              "Example: tide_capture --preview .tmp/story.run .tmp/preview\n"
              "Exit 0 on success, 1 on write/replay error, 2 on argument error.");
}
} // namespace
int main(int argc, char** argv) {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        help();
        return 0;
    }
    if (argc != 4 || std::string(argv[1]) != "--preview") {
        help();
        return 2;
    }
    try {
        auto reel = std::make_unique<Reel>(fs::path(argv[3]));
        reel->run(fs::path(argv[2]));
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
    return 0;
}
