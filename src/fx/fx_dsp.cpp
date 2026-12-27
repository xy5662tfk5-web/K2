#include "fx/fx_dsp.h"

#include <algorithm>

namespace k2 {

namespace {

enum Source : uint8_t { TermAgain, Memory, Sum, Input, OldSum, MemoryKept, Kept, OldSumKept };

// The low digit of an operation: the term that the next one adds or subtracts. 7 makes that nothing, but the term is shifted on
// behind it, and a later 8, 9 or B goes on from there: this gives the coefficients of the firmware's filters exactly.
struct Next {
    Source source;
    double gain;
};
constexpr Next kNext[16] = {{Memory, 1}, {Memory, .5}, {MemoryKept, .5}, {Input, 1}, {TermAgain, 0}, {TermAgain, 0},
                            {TermAgain, 0}, {TermAgain, .125}, {TermAgain, .25}, {TermAgain, .5}, {OldSum, 1}, {TermAgain, .125},
                            {OldSumKept, 1}, {OldSum, .5}, {Kept, 1}, {Memory, .25}};

}  // namespace

void FxDsp::reset() {
    microcode_.fill(0);
    memory_.fill(0);
    std::fill(latch_, latch_ + 4, uint8_t(0));
    count_ = 0;
    counterOn_ = false;
    base_ = last_ = 0;
    skip_ = false;
    sum_ = term_ = read_ = store_ = kept_ = 0;
}

void FxDsp::latch(int n, uint8_t v) {
    if (n == 3 && v & 0x20 && !(latch_[3] & 0x20)) microcode_[size_t((v & 7) << 8 | latch_[2])] = uint16_t(latch_[0] << 8 | latch_[1]);
    latch_[n] = v;
}

// ponytail: doubles, the chip's 20-bit rounding is left out
void FxDsp::sample(double in, double out[2]) {
    const uint16_t* code = bank(latch_[3] >> 3 & 3);
    // The first 16 operations, not their addresses, come from the counter's row while the chorus is on.
    const uint16_t* first = latch_[3] & 0x40 ? code : bank(4) + (count_ >> 2) * 16;
    double left = 0, right = 0, sum = sum_, term = term_, read = read_, store = store_, kept = kept_;
    uint16_t last = last_;
    bool skip = skip_;
    for (int k = 0; k < 240; ++k) {
        const uint8_t op = uint8_t(k < 16 ? first[k] : code[k]);
        const bool second = k & 1;
        const double old = sum;
        sum = std::clamp((op & 0x20 ? sum : 0) + (skip ? 0 : op & 0x10 ? term : -term), -1., 1.);
        if (!second && (op & 0x80 || (op & 15) == 3)) memory_[last] = store;
        if (op & 0x40) (second ? left : right) = sum;
        if (second && op & 0x80) store = sum > 1e-20 || sum < -1e-20 ? sum : 0;  // a tail must not fade into slow denormals
        const Next& next = kNext[op & 15];
        skip = (op & 15) == 7;
        switch (next.source) {
            case TermAgain: term *= next.gain; break;
            case Memory: term = read * next.gain; break;
            case Sum: term = sum * next.gain; break;
            case Input: term = in * next.gain; break;
            case OldSum: term = old * next.gain; break;
            case MemoryKept: kept = read; term = read * next.gain; break;
            case Kept: term = kept * next.gain; break;
            case OldSumKept: kept = old; term = old; break;
        }
        if (second) {
            last = uint16_t((code[k] & 0xFF00) + (code[k - 1] >> 8) + base_);
            read = memory_[last];
        }
    }
    sum_ = sum;
    term_ = term;
    read_ = read;
    store_ = store;
    kept_ = kept;
    last_ = last;
    skip_ = skip;
    ++base_;
    out[0] = left;
    out[1] = right;
    for (int i = 0; i < 4 && counterOn_ && !atEnd(); ++i) count_ = uint8_t(count_ + (latch_[3] & 0x80 ? -1 : 1));
}

}  // namespace k2
