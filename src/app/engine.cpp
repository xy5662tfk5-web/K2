#include "app/engine.h"

#include <algorithm>
#include <cmath>

#include "k2/buttons.h"

namespace k2::app {

namespace {

constexpr uint64_t kMs = 16000;

bool programPage(Machine& m, int seconds) {
    for (int i = 0; i < seconds * 10; ++i) {
        m.run(100 * kMs);
        if (m.screen().find("ProgramMode") != std::string::npos) return true;
    }
    return false;
}

}  // namespace

std::vector<uint8_t> Engine::factoryRam(const Roms& roms, std::string& err) {
    auto m = Machine::create(roms, err);
    if (!m) return {};
    m->powerOn();
    m->run(3000 * kMs);
    for (bool down : {true, false}) {  // ENTER in the hard reset menu
        m->scanner.button(uint8_t(Button::Enter), down);
        m->run(100 * kMs);
    }
    if (!programPage(*m, 180)) {
        err = "the K2000 did not finish its hard reset";
        return {};
    }
    m->run(1000 * kMs);
    return m->ram();
}

std::unique_ptr<Engine> Engine::create(const Roms& roms, const std::vector<uint8_t>& ram, const std::vector<int16_t>& samples, std::string& err) {
    auto m = Machine::create(roms, err);
    if (!m) return nullptr;
    if (!m->setRam(ram)) {
        err = "memory of " + std::to_string(ram.size()) + " bytes, expected " + std::to_string(m->ram().size());
        return nullptr;
    }
    if (!m->setSamples(samples)) {
        err = "more samples than fit";
        return nullptr;
    }
    m->powerOn();
    programPage(*m, 10);
    m->run(500 * kMs);
    for (uint8_t b; m->midiOut(b);) {}  // what it said while starting
    return std::unique_ptr<Engine>(new Engine(std::move(m)));
}

Engine::Engine(std::unique_ptr<Machine> m) : machine_(std::move(m)) {
    for (int i = 0; i < kControls; ++i) want_[size_t(i)] = told_[size_t(i)] = i == int(Control::PitchWheel) ? 8192 : 0;
    prepare(rate_);
    show();
}

void Engine::prepare(double rate) {
    rate_ = std::max(rate, 8000.);
    resampler_ = std::make_unique<Resampler>(rate_);
}

int Engine::latency(double rate) { return int(std::lround((Resampler::half(rate) + Fx::kDelay) * rate / 48000)); }

bool Engine::picture(Picture& p, bool any) {
    const bool fresh = ready_.load(std::memory_order_relaxed) & 4;
    if (!fresh && !any) return false;
    if (fresh) reading_ = ready_.exchange(reading_, std::memory_order_acq_rel) & 3;
    p = pictures_[size_t(reading_)];
    return true;
}

void Engine::setVolume(float position, float boost) {
    const double target = kFull * double(position) * double(position) * double(boost);
    hold_ = boost > 1;
    if (!hold_) limit_ = 1;
    if (target == target_) return;
    target_ = target;
    step_ = (target_ - gain_) / kRamp;
    ramp_ = kRamp;
}

void Engine::tick() {
    Scanner& panel = machine_->scanner;
    PanelEvent e;
    while (panel.room() > 64 && events_.pop(e)) {
        if (e.kind == PanelEvent::Button) panel.button(e.code, e.value != 0);
        else if (e.kind == PanelEvent::Wheel) panel.wheel(e.value);
        else panel.key(e.code, uint8_t(e.value));
    }
    const uint64_t n = frames_ / kTick;
    if (n % 3 == 0 && !panel.waiting())  // so that keys and buttons never wait behind them
        for (size_t i = 0; i < size_t(kControls); ++i) {
            const int v = want_[i].load(std::memory_order_relaxed);
            if (v == told_[i]) continue;
            told_[i] = v;
            panel.control(Control(i), v);
        }
    if (n % 10 == 0) show();
}

void Engine::show() {
    Picture& p = pictures_[size_t(writing_)];
    machine_->lcd.picture(p.pixels.data());
    p.leds = machine_->scanner.leds();
    p.contrast = machine_->scanner.contrast();
    if (p == shown_) return;
    shown_ = p;
    writing_ = ready_.exchange(writing_ | 4, std::memory_order_acq_rel) & 3;
}

void Engine::render(float* const out[10], int frames) {
    for (int done = 0; done < frames;) {
        const int n = std::min(kPiece, frames - done);
        for (int left = resampler_->needed(n); left > 0;) {
            if (frames_ % kTick == 0) tick();
            double made[kTick][8];
            const int count = std::min(left, int(kTick - frames_ % kTick));
            machine_->render(made, count);
            for (int i = 0; i < count; ++i) filter_.process(made[i]);
            resampler_->push(made, count);
            frames_ += uint64_t(count);
            left -= count;
        }
        for (uint8_t b; machine_->midiOut(b);)
            if (sentCount_ < int(sent_.size())) sent_[size_t(sentCount_++)] = {done, b};
        double pairs[kPiece][8];
        resampler_->pull(pairs, n);
        for (int i = 0; i < n; ++i, ++done) {
            if (ramp_) gain_ = --ramp_ ? gain_ + step_ : target_;
            const double* p = pairs[i];
            double mix[2] = {(p[0] + p[2] + p[4] + p[6]) * gain_, (p[1] + p[3] + p[5] + p[7]) * gain_};
            if (hold_) {  // down at once, back up within a second
                limit_ += (1 - limit_) * 5 / rate_;
                const double peak = std::max(std::abs(mix[0]), std::abs(mix[1]));
                if (peak * limit_ > .98) limit_ = .98 / peak;
                for (double& x : mix) x *= limit_;
            }
            for (int side = 0; side < 2; ++side)
                if (out[side]) out[side][done] = float(mix[side]);
            for (int k = 0; k < 8; ++k)
                if (out[k + 2]) out[k + 2][done] = float(p[k]);
        }
    }
}

}  // namespace k2::app
