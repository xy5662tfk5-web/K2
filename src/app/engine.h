#pragma once
// The machine for an audio callback: the host's sample rate, MIDI and the panel. No file access; nothing here
// allocates, locks or waits on the audio thread.
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "app/midi_split.h"
#include "app/resampler.h"
#include "app/spsc_ring.h"
#include "k2/machine.h"
#include "k2/output.h"

namespace k2::app {

struct PanelEvent {
    enum Kind : uint8_t { Button, Wheel, Key } kind;
    uint8_t code;   // of the button, or the note
    int16_t value;  // Button: 1 down, 0 up. Wheel: clicks. Key: velocity, 0 = up
};

struct Picture {
    std::array<uint8_t, Lcd::kPictureSize> pixels{};  // row by row, bit 7 left
    uint8_t leds = 0, contrast = 0x40;
    bool operator==(const Picture& o) const { return pixels == o.pixels && leds == o.leds && contrast == o.contrast; }
};

class Engine {
public:
    static std::vector<uint8_t> factoryRam(const Roms& roms, std::string& err);  // memory after a hard reset; takes about 4 s
    // Powers on and runs until the program page shows, at most 10 s of machine time, then half a second more.
    static std::unique_ptr<Engine> create(const Roms& roms, const std::vector<uint8_t>& ram, const std::vector<int16_t>& samples, std::string& err);
    void prepare(double rate);  // before the first render(), and with the audio stopped; the machine goes on where it was
    static int latency(double rate);  // host frames from a note to its sound, beyond the machine's own time
    std::vector<uint8_t> ram() const { return machine_->ram(); }  // not during render()
    std::vector<int16_t> samples() const { return machine_->samples(); }  // the user's; not during render()
    Machine& machine() { return *machine_; }                      // for tests

    // Any one thread:
    bool post(const PanelEvent& e) { return events_.push(e); }  // false when 256 wait
    void set(Control c, int value) { want_[size_t(c)].store(value, std::memory_order_relaxed); }  // the last one counts
    bool picture(Picture& p, bool any = false);  // the newest; false when it is the one of the last call, unless any will do

    // Audio thread:
    bool midi(const uint8_t* data, int size) { return machine_->midi(data, size); }  // enters before the next frame rendered
    void render(float* const out[10], int frames);  // Mix, A, B, C, D; a null pointer is left out
    // Of Mix: the slider, 0 to 1, and a factor. Above 1 the peaks are held below full scale.
    void setVolume(float position, float boost = 1);
    template <class F> void midiOut(F&& message) {  // after each render(): (frame in it, data, size)
        for (int i = 0; i < sentCount_; ++i)
            split_.feed(sent_[size_t(i)].byte, [&](const uint8_t* data, int size) { message(sent_[size_t(i)].frame, data, size); });
        sentCount_ = 0;
    }

private:
    static constexpr int kPiece = 32, kTick = 160;
    static constexpr double kFull = .25;  // the mix with the volume full up: a usual chord peaks near -12 dB
    static constexpr int kRamp = 480;
    explicit Engine(std::unique_ptr<Machine> m);
    void tick();  // every kTick machine frames: panel events, controls, pictures
    void show();  // a new picture, when it has changed

    std::unique_ptr<Machine> machine_;
    std::unique_ptr<Resampler> resampler_;
    PairFilter filter_;
    double rate_ = 48000;
    uint64_t frames_ = 0;  // machine frames rendered
    double gain_ = kFull, target_ = kFull, step_ = 0;
    int ramp_ = 0;
    double limit_ = 1;     // what the peaks have brought the gain down to
    bool hold_ = false;    // the peaks

    SpscRing<PanelEvent, 256> events_;
    std::array<std::atomic<int>, kControls> want_;
    std::array<int, kControls> told_;  // what the OS knows
    std::array<Picture, 3> pictures_;  // one being written, one ready, one being read
    std::atomic<int> ready_{1};        // + 4: not read yet
    int writing_ = 0, reading_ = 2;
    Picture shown_;

    struct Sent {
        int frame;
        uint8_t byte;
    };
    std::array<Sent, 4096> sent_;
    int sentCount_ = 0;
    MidiSplit split_;
};

}  // namespace k2::app
