#pragma once
// The effects LSI of the DSP-256XL with its microcode RAM, delay RAM and chorus counter. What the bits mean: decode/NOTES.md
// (EFFECTS) and the K2000 service manual, schematic of the audio board, sheet 7.
#include <array>
#include <cstddef>
#include <cstdint>

namespace k2 {

class FxDsp {
public:
    void reset();
    void latch(int n, uint8_t v);  // $200-$3FF, n = address & 3: word high, word low, address low, control
    void counterOn(bool on) { counterOn_ = on; }  // port 1 bit 4
    bool irq() const { return counterOn_ && atEnd(); }
    void sample(double in, double out[2]);  // one of 33,333 a second, full scale 1
    const uint16_t* bank(int n) const { return &microcode_[std::size_t(n) * 256]; }

private:
    bool atEnd() const { return count_ == (latch_[3] & 0x80 ? 0 : 255); }

    std::array<uint16_t, 2048> microcode_{};
    std::array<double, 65536> memory_{};
    uint8_t latch_[4] = {}, count_ = 0;
    bool counterOn_ = false, skip_ = false;  // skip_: the next operation adds nothing
    uint16_t base_ = 0, last_ = 0;           // delay address of the newest sample; address of the instruction before
    double sum_ = 0, term_ = 0, read_ = 0, store_ = 0, kept_ = 0;
};

}  // namespace k2
