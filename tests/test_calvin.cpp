#include <algorithm>
#include <cmath>
#include <utility>

#include "calvin/calvin.h"
#include "check.h"

namespace {

constexpr double kPi = 3.14159265358979323846;

struct Player {
    k2::Calvin c;
    int32_t out[24];

    explicit Player(std::vector<int16_t> rom) : c(std::move(rom)) {}
    void address(int voice, int at, uint32_t v) {
        c.write(uint32_t(voice * 32 + at), uint16_t(v >> 16));
        c.write(uint32_t(voice * 32 + at + 2), uint16_t(v));
    }
    void start(int voice, uint32_t start, uint32_t loop, uint32_t end, int rate, int run = 1) {
        c.write(uint32_t(voice * 32 + 0x16), 0);
        c.write(uint32_t(voice * 32 + 0x12), uint16_t(rate));
        address(voice, 0, start);
        address(voice, 4, end);
        address(voice, 8, loop);
        c.write(uint32_t(voice * 32 + 0x16), uint16_t(run));
    }
    std::vector<int32_t> play(int voice, int count) {
        std::vector<int32_t> v;
        for (int i = 0; i < count; ++i) {
            c.sample(out);
            v.push_back(out[voice]);
        }
        return v;
    }
};

std::vector<int16_t> sine(int words, double period) {
    std::vector<int16_t> v;
    for (int i = 0; i < words; ++i) v.push_back(int16_t(std::lround(20000 * std::sin(2 * kPi * i / period))));
    return v;
}

int32_t peak(const std::vector<int32_t>& v) {
    int32_t p = 0;
    for (int32_t x : v) p = std::max(p, std::abs(x));
    return p;
}

}  // namespace

TEST(calvin_constant) {
    Player p(std::vector<int16_t>(1000, 10000));
    p.start(5, 0, 0, 999, 0x8000);
    p.play(5, 100);
    CHECK(std::abs(p.out[5] - 10000 * 32768) < 65536);
    for (int n = 0; n < 24; ++n)
        if (n != 5) CHECK_EQ(p.out[n], 0);
}

TEST(calvin_stopped) {
    Player p(std::vector<int16_t>(1000, 10000));
    p.start(0, 0, 0, 999, 0x8000, 0);
    CHECK_EQ(peak(p.play(0, 50)), 0);
    CHECK_EQ(p.c.read(0x12), 0x8000);
    CHECK_EQ(p.c.read(0x06), 999);
    CHECK(p.c.read(0x402) & 0x40);
    p.c.write(0x16, 1);
    CHECK(peak(p.play(0, 50)) > 0);
    p.c.write(0x16, 0);
    CHECK_EQ(peak(p.play(0, 50)), 0);
}

TEST(calvin_loop_length) {
    Player p(sine(100, 100));
    p.start(0, 0, 0, 99, 0x8000);
    const auto v = p.play(0, 500);
    for (size_t i = 150; i < 400; ++i) CHECK_EQ(v[i], v[i + 100]);
}

TEST(calvin_rate) {
    for (const auto& [rate, period] : {std::pair<int, size_t>{0x4000, 200}, {0xFFFF, 50}}) {
        Player p(sine(100, 100));
        p.start(0, 0, 0, 99, rate);
        const auto v = p.play(0, 900);
        for (size_t i = 250; i < 600; ++i) CHECK(std::abs(v[i] - v[i + period]) < peak(v) / 100);
    }
}

TEST(calvin_clean) {
    Player p(sine(40000, 40));
    p.start(0, 0, 0, 39999, 0x4D0A);
    const auto v = p.play(0, 4000);
    double error = 0;
    for (int i = 100; i < 4000; ++i)
        error = std::max(error, std::abs(v[size_t(i)] / 32768. - 20000 * std::sin(2 * kPi * i * 0x4D0A / 32768. / 40)));
    CHECK(error < 20000 * .001);  // -60 dB
}

TEST(calvin_start_after_loop_start) {
    std::vector<int16_t> rom(1000);
    for (int i = 0; i < 1000; ++i) rom[size_t(i)] = int16_t(i * 20);
    for (uint32_t start : {100u, 700u}) {  // before the loop, and inside it
        Player p(rom);
        p.start(0, start, 500, 899, 0x8000);
        const auto v = p.play(0, 1500);
        const auto word = [&](size_t i) { return double(v[i]) / 32768 / 20; };
        CHECK(std::abs(word(50) - (start + 50)) < 1);
        const size_t wrap = 900 - start;
        CHECK(std::abs(word(wrap + 50) - 550) < 1);
        CHECK(std::abs(word(wrap + 450) - 550) < 1);
    }
}

TEST(calvin_one_shot) {
    std::vector<int16_t> rom(200, 3000);
    rom.back() = 5000;
    Player p(rom);
    p.start(0, 0, 199, 199, 0x8000);
    p.play(0, 400);
    CHECK(std::abs(p.out[0] - 5000 * 32768) < 65536);
}

TEST(calvin_restart) {
    Player p(sine(1000, 77));
    p.start(0, 3, 500, 999, 0x5123);
    const auto a = p.play(0, 3000);
    p.start(0, 3, 500, 999, 0x5123);
    CHECK(a == p.play(0, 3000));
    p.c.write(0x16, 1);  // still running: no new start
    CHECK(a != p.play(0, 3000));
}

TEST(calvin_rate_glides) {
    // A ramp of words shows the position: after n samples from rate a to b it has moved by the sum of the rates.
    std::vector<int16_t> rom(20000);
    for (size_t i = 0; i < rom.size(); ++i) rom[i] = int16_t(i);
    Player p(rom);
    p.start(0, 0, 0, 19999, 0x4000);
    const auto at = [&] { return p.out[0] / 32768.; };
    p.play(0, 101);
    CHECK(std::abs(at() - 50) < .1);
    p.c.write(0x12, 0x8000);
    p.play(0, 240);
    const double half = at();
    CHECK(std::abs(half - (50 + 240 * .625)) < 1);  // .5 to .75
    p.play(0, 240);
    CHECK(std::abs(at() - half - 240 * .875) < 1);  // .75 to 1
    const double full = at();
    p.play(0, 1000);
    CHECK(std::abs(at() - full - 1000) < 1);
}

namespace {

// Which words of a ramp are heard, one per sample at rate 1.
std::vector<int> words(Player& p, int count) {
    std::vector<int> v;
    for (int32_t x : p.play(0, count)) v.push_back(x >> 15);
    return v;
}

Player ramp() {
    std::vector<int16_t> rom(1000);
    for (size_t i = 0; i < rom.size(); ++i) rom[i] = int16_t(i);
    return Player(rom);
}

}  // namespace

TEST(calvin_bidirectional) {
    Player p = ramp();
    p.start(0, 100, 100, 109, 0x8000, 5);
    const std::vector<int> heard = words(p, 45);
    for (int i = 0; i < 45; ++i) CHECK_EQ(heard[size_t(i)], 109 - std::abs(9 - i % 18));
    p.start(0, 200, 200, 200, 0x8000, 5);  // a single word
    for (int w : words(p, 5)) CHECK_EQ(w, 200);
}

TEST(calvin_bidirectional_turns_smoothly) {
    // Between the words: a whole cosine period from peak to trough, played both ways, is one endless cosine.
    std::vector<int16_t> rom;
    for (int i = 0; i <= 20; ++i) rom.push_back(int16_t(std::lround(20000 * std::cos(kPi * i / 20))));
    Player p(rom);
    p.start(0, 0, 0, 20, 0x4000, 5);
    const auto y = p.play(0, 400);
    for (int i = 100; i < 400; ++i) CHECK(std::abs(y[size_t(i)] / 32768. - 20000 * std::cos(kPi * i / 40)) < 20);
}

TEST(calvin_reverse) {
    Player p = ramp();
    p.start(0, 109, 100, 109, 0x8000, 3);
    const std::vector<int> heard = words(p, 25);
    for (int i = 0; i < 25; ++i) CHECK_EQ(heard[size_t(i)], 109 - i % 10);
    p.start(0, 150, 100, 109, 0x8000, 3);  // from above its end: down to the loop point, then round the loop
    const std::vector<int> above = words(p, 80);
    for (int i = 0; i < 80; ++i) CHECK_EQ(above[size_t(i)], i <= 50 ? 150 - i : 109 - (i - 51) % 10);
    p.start(0, 150, 100, 100, 0x8000, 3);  // once
    const std::vector<int> once = words(p, 80);
    for (int i = 0; i < 80; ++i) CHECK_EQ(once[size_t(i)], std::max(100, 150 - i));
}

TEST(calvin_noise) {
    const auto play = [](int voice, int rate) {
        Player p(std::vector<int16_t>(10));
        p.start(voice, 0, 0, 0, rate, 7);
        return p.play(voice, 100000);
    };
    const auto a = play(0, 0x8000);
    double mean = 0, square = 0;
    for (int32_t x : a) mean += x / 1073741824. / double(a.size()), square += std::pow(x / 1073741824., 2) / double(a.size());
    CHECK(std::abs(mean) < .02);
    CHECK(std::abs(std::sqrt(3 * square) - 1) < .02);
    CHECK(a == play(0, 0x8000));
    CHECK(a != play(1, 0x8000));

    const auto above9k = [](const std::vector<int32_t>& y) {
        double sum = 0;
        for (int bin = 192; bin < 512; bin += 5) {
            double re = 0, im = 0;
            for (int i = 0; i < 1024; ++i) {
                const double w = (1 - std::cos(2 * kPi * i / 1024)) * y[size_t(1000 + i)];
                re += w * std::cos(2 * kPi * bin * i / 1024);
                im += w * std::sin(2 * kPi * bin * i / 1024);
            }
            sum += re * re + im * im;
        }
        return sum;
    };
    CHECK(above9k(play(0, 0x2000)) < .01 * above9k(a));
}

TEST(calvin_bad_addresses) {
    const uint32_t bad[][3] = {{0, 0, 1000}, {0, 500, 400}, {0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF}, {0, 0, 0x80000000}};
    for (int run : {1, 3, 5})
        for (const auto& b : bad) {
            Player p(std::vector<int16_t>(1000, 10000));
            p.start(0, b[0], b[1], b[2], 0xFFFF, run);
            CHECK_EQ(peak(p.play(0, 3000)), 0);
        }
    for (const auto& [start, run] : {std::pair<uint32_t, int>{500, 1}, {500, 5}, {1000, 3}}) {  // above the end, forwards; and past the ROM
        Player p(std::vector<int16_t>(1000, 10000));
        p.start(0, start, 0, 400, 0xFFFF, run);
        CHECK_EQ(peak(p.play(0, 3000)), 0);
    }
    Player below(std::vector<int16_t>(1000, 10000));
    below.start(0, 0, 500, 999, 0xFFFF, 3);  // reverse from below its loop
    CHECK_EQ(peak(below.play(0, 3000)), 0);
    for (int run : {1, 3, 5}) {
        Player edge(std::vector<int16_t>(1000, 10000));
        edge.start(0, 999, 999, 999, 0xFFFF, run);
        CHECK(peak(edge.play(0, 100)) > 0);
    }
}

TEST(calvin_past) {  // the last samples once more, in every direction of play, before and after the loop is reached
    const auto rom = sine(3000, 37.3);
    for (int mode : {0, 1, 2})
        for (int played : {500, 5000})
            for (uint32_t loop : {100u, 1900u, 2000u}) {
                Player p(rom);
                p.start(3, mode == 1 ? 2000 : 0, mode == 1 ? 100 : loop, 2000, 0x9123, 1 | mode << 1);
                const auto all = p.play(3, played);
                std::vector<int32_t> past(300);
                p.c.past(3, past.data(), 300);
                CHECK(std::equal(past.begin(), past.end(), all.end() - 300));
                CHECK(p.play(3, 1)[0] != 0);
            }
    for (int played : {500, 5000}) {  // backwards from above the end
        Player p(rom);
        p.start(3, 2500, 1900, 2000, 0x9123, 3);
        const auto all = p.play(3, played);
        std::vector<int32_t> past(300);
        p.c.past(3, past.data(), 300);
        CHECK(std::equal(past.begin(), past.end(), all.end() - 300));
    }
    Player broken(rom);
    broken.start(0, 0, 2001, 2000, 0x8000);  // no loop at all: silent
    int32_t past[4] = {1, 1, 1, 1};
    broken.c.past(0, past, 4);
    CHECK(!past[0] && !past[3]);
}

TEST(calvin_plays_ram) {
    const std::vector<int16_t> wave = sine(2000, 37);
    std::vector<int16_t> ram(3000);
    std::copy(wave.begin(), wave.end(), ram.begin() + 1000);
    k2::Calvin both(std::vector<int16_t>(500), ram.data(), ram.size());
    Player a(wave), b({});
    b.c = std::move(both);
    a.start(3, 0, 100, 1999, 0x9000);
    b.start(3, 0x2000000 + 1000, 0x2000000 + 1100, 0x2000000 + 2999, 0x9000);
    CHECK(a.play(3, 5000) == b.play(3, 5000) && peak(a.play(3, 100)) > 1000);
    b.start(3, 0x2000000, 0x2000000, 0x2000000 + 3000, 0x8000);  // past the end
    CHECK_EQ(peak(b.play(3, 100)), 0);
    b.start(3, 0x1FFFFFF, 0x1FFFFFF, 0x2000000 + 2000, 0x8000);  // begins outside
    CHECK_EQ(peak(b.play(3, 100)), 0);
}
