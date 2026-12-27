#include "Processor.h"

#include "Panel.h"
#include "app/rom_id.h"

namespace {

using Bytes = std::vector<uint8_t>;

Bytes load(const juce::File& file) {
    juce::MemoryBlock data;
    if (!file.existsAsFile() || !file.loadFileAsData(data)) return {};
    const auto* p = static_cast<const uint8_t*>(data.getData());
    return {p, p + data.getSize()};
}

bool save(const juce::File& file, const Bytes& data) {  // whole or not at all
    juce::TemporaryFile temporary(file);
    return file.getParentDirectory().createDirectory().wasOk() && temporary.getFile().replaceWithData(data.data(), data.size()) &&
           temporary.overwriteTargetFileWithTemporary();
}

// Every file in the folder and one level below, whatever its name.
std::map<juce::String, Bytes> findRoms(const juce::File& folder) {
    std::map<juce::String, Bytes> found;
    if (!folder.isDirectory()) return found;
    auto files = folder.findChildFiles(juce::File::findFiles, false);
    for (const auto& below : folder.findChildFiles(juce::File::findDirectories, false))
        files.addArray(below.findChildFiles(juce::File::findFiles, false));
    for (const auto& f : files) {
        const auto size = f.getSize();
        if (size > 0x100000 || size < 1024 || !juce::isPowerOfTwo(size)) continue;
        Bytes data = load(f);
        if (const char* name = k2::app::romName(data)) found.emplace(name, std::move(data));
        if (found.size() == std::size(k2::app::kRomNames)) break;
    }
    return found;
}

juce::StringArray missingFor(const std::map<juce::String, Bytes>& found, const juce::String& os) {
    juce::StringArray missing;
    for (const char* name : k2::app::kRomNames)
        if (k2::app::romNeeded(name, os.toStdString()) && !found.count(name)) missing.add(name);
    return missing;
}

// What both versions need, and what each needs of its own.
juce::String missingText(const std::map<juce::String, Bytes>& found) {
    const auto a = missingFor(found, kOsVersions[0]), b = missingFor(found, kOsVersions[1]);
    juce::StringArray both, onlyA, onlyB;
    for (const auto& n : a) (b.contains(n) ? both : onlyA).add(n);
    for (const auto& n : b)
        if (!a.contains(n)) onlyB.add(n);
    juce::StringArray text;
    if (!both.isEmpty()) text.add(both.joinIntoString(", "));
    if (!onlyA.isEmpty() && !onlyB.isEmpty())
        text.add(onlyA.joinIntoString(", ") + " (for OS v" + kOsVersions[0] + ") or " + onlyB.joinIntoString(", ") + " (for OS v" + kOsVersions[1] + ")");
    return text.joinIntoString("; and ");
}

bool goodRam(const Bytes& ram) { return ram.size() == 0x42000 || ram.size() == 0x102000; }  // without and with the P/RAM option

juce::String pack(const void* data, size_t size, int level) {
    juce::MemoryOutputStream packed;
    juce::GZIPCompressorOutputStream(packed, level).write(data, size);
    return juce::Base64::toBase64(packed.getData(), packed.getDataSize());
}

juce::MemoryBlock unpack(const juce::String& text, size_t most) {  // empty when damaged; more than most is cut one byte later
    juce::MemoryOutputStream packed;
    juce::MemoryBlock data;
    if (!juce::Base64::convertFromBase64(packed, text)) return data;
    juce::MemoryInputStream in(packed.getData(), packed.getDataSize(), false);
    juce::GZIPDecompressorInputStream(in).readIntoMemoryBlock(data, int(most + 1));
    return data;
}

std::vector<int16_t> toSamples(const void* data, size_t bytes) {
    std::vector<int16_t> v(bytes / 2);
    if (!v.empty()) std::memcpy(v.data(), data, v.size() * 2);
    return v;
}
constexpr size_t kMostSamples = k2::Machine::kSampleWords * 2;  // bytes

juce::File settingsFolder() {
    const auto other = juce::SystemStats::getEnvironmentVariable("K2_SETTINGS_DIR", {});  // for the checks
    return other.isNotEmpty() ? juce::File(other)
                              : juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("K2000 Reborn");
}

juce::PropertiesFile::Options settingsOptions() {
    juce::PropertiesFile::Options o;
    o.storageFormat = juce::PropertiesFile::storeAsXML;
    o.millisecondsBeforeSaving = 0;
    return o;
}

constexpr const char* kControlIds[] = {"pitchWheel", "modWheel", "dataSlider", "pressure", "controlPedal", "footSwitch1", "footSwitch2"};
static_assert(std::size(kControlIds) == size_t(k2::kControls));  // in the order of k2::Control

juce::AudioProcessorValueTreeState::ParameterLayout layout() {
    const char* const names[] = {"Pitch Wheel", "Mod Wheel", "Data Slider", "Pressure", "Control Pedal", "Foot Switch 1", "Foot Switch 2"};
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    // Not full up at first: the loudest demo song peaks 3.4 dB over full scale there.
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("volume", 1), "Volume", 0.f, 1.f, .8f));
    for (size_t i = 0; i < std::size(kControlIds); ++i) {
        const juce::ParameterID id(kControlIds[i], 1);
        if (i < size_t(k2::Control::FootSwitch1))
            l.add(std::make_unique<juce::AudioParameterFloat>(id, names[i], 0.f, 1.f, i ? 0.f : .5f));
        else
            l.add(std::make_unique<juce::AudioParameterBool>(id, names[i], false));
    }
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID("boost", 1), "Level Boost", juce::StringArray{"0 dB", "+6 dB", "+12 dB", "+18 dB"}, 1));
    return l;
}

constexpr int kMidiBuffer = 1 << 17;  // bytes set aside, so that a block's MIDI needs no memory

}  // namespace

juce::AudioProcessor::BusesProperties K2Processor::buses() {
    auto b = BusesProperties().withOutput("Mix", juce::AudioChannelSet::stereo(), true);
    for (const char* name : {"A", "B", "C", "D"}) b = b.withOutput(name, juce::AudioChannelSet::stereo(), false);
    return b;
}

K2Processor::K2Processor(bool standalone)
    : AudioProcessor(buses()), standalone_(standalone), folder_(settingsFolder()),
      settings_(folder_.getChildFile("settings.xml"), settingsOptions()), params_(*this, nullptr, "PARAMETERS", layout()),
      window_("K2000 Reborn " + juce::String::toHexString(folder_.hashCode64())), first_(standalone && window_.enter(0)),
      drives_([this](k2::Drive d) {
          const std::lock_guard<std::recursive_mutex> state(stateLock_);  // not while an engine is being exchanged
          const auto m = drives_.medium(d);  // before the callback lock: the drives may be reading a file
          const juce::ScopedLock callback(getCallbackLock());
          if (engine_) engine_->machine().insert(d, m);
      }) {
    wantedOs_ = standalone_ ? settings_.getValue("os", kOsVersions[0]) : juce::String(kOsVersions[0]);
    for (size_t i = 0; i < controls_.size(); ++i) controls_[i] = params_.getRawParameterValue(kControlIds[i]);
    volume_ = params_.getRawParameterValue("volume");
    boost_ = params_.getRawParameterValue("boost");
    in_.ensureSize(kMidiBuffer);
    out_.ensureSize(kMidiBuffer);
    startTimer(2000);
}

K2Processor::~K2Processor() {
    stopTimer();
    if (worker_.joinable()) worker_.join();
    saveMemory();
}

juce::String K2Processor::message() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (message_.isNotEmpty() || note_.isNotEmpty()) return message_.isNotEmpty() ? message_ : note_;
    if (const auto project = projectNote(); project.isNotEmpty()) return project;
    if (const auto disks = drives_.problem(); disks.isNotEmpty()) return disks;
    return standalone_ && !first_ ? "K2000 Reborn is already open. Changes to the memory are not saved in this window." : "";
}

juce::File K2Processor::romFolder() {
    const auto path = settings_.getValue("romFolder");
    return juce::File::isAbsolutePath(path) ? juce::File(path) : juce::File();
}

bool K2Processor::setRomFolder(const juce::File& folder, juce::String& err) {
    const auto found = findRoms(folder);
    if (!missingFor(found, kOsVersions[0]).isEmpty()) {
        err = "K2000 OS v3.87C is required for this macOS build. Not in this folder: " +
              missingFor(found, kOsVersions[0]).joinIntoString(", ");
        return false;
    }
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    reloadSettings();  // another instance may have changed something else
    settings_.setValue("romFolder", folder.getFullPathName());
    look(found);
    if (!engine_) {
        start({});
        return true;
    }
    if (!unread_) note_ = {};
    if (wantedOs_ != os_ && there_.contains(wantedOs_)) setOs(wantedOs_);  // its files were missing until now
    return true;
}

void K2Processor::look(const Found& found) {
    there_ = {};
    addForOther_ = {};
    for (const char* os : kOsVersions) {
        const auto missing = missingFor(found, os);
        if (missing.isEmpty()) there_.add(os);
        else addForOther_ = juce::String("To use OS v") + os + " as well, add " + missing.joinIntoString(", ") + ".";
    }
    if (there_.isEmpty()) addForOther_ = {};
}

bool K2Processor::haveRoms(const juce::String& os) {
    reloadSettings();  // another instance may have chosen the folder
    const auto found = findRoms(romFolder());
    look(found);
    if (there_.contains(os)) {
        if (!unread_) note_ = {};
        return true;
    }
    note_ = "OS v" + os + " can't be started. Not in " + romFolder().getFullPathName() + ": " + missingFor(found, os).joinIntoString(", ");
    return false;
}

juce::String K2Processor::projectNote() const {
    if (!engine_ || working_) return {};
    if (held_.count(os_)) return "The memory in this project is damaged. It stays in the project as it is; changes are not saved until you erase the memory.";
    if (wantedOs_ == os_ || !held_.count(wantedOs_)) return {};
    const bool known = juce::StringArray(kOsVersions, int(std::size(kOsVersions))).contains(wantedOs_);
    return "The memory in this project is from OS " + wantedOs_ + (known ? ", whose ROM files are not in the ROM folder" : "") + ". It stays in the project as it is.";
}

void K2Processor::timerCallback() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (++ticks_ % 30 == 0) saveMemory();
    if (engine_ || message_.isEmpty()) return;
    reloadSettings();  // another instance may have chosen the folder
    if (romFolder().getFullPathName() != triedFolder_) start({});
}

K2Processor::Memory K2Processor::current(bool withSamples) {
    Memory m;
    if (!engine_) return m;
    m.os = os_;
    const k2::Machine& machine = engine_->machine();
    constexpr size_t kPiece = k2::Machine::kPieceWords;
    for (int attempt = 0; attempt < 3; ++attempt) {  // the audio goes on; if the OS wrote meanwhile, once more
        m.writes = machine.sampleWrites();
        m.samples.clear();
        for (size_t i = 0; withSamples && i < k2::Machine::kPieces; ++i) {
            std::vector<int16_t> piece(kPiece);
            {
                const juce::ScopedLock lock(getCallbackLock());
                if (!machine.samplePiece(i, piece.data())) continue;
            }
            size_t end = kPiece;
            while (end && !piece[end - 1]) --end;
            if (!end) continue;
            m.samples.resize(i * kPiece);
            m.samples.insert(m.samples.end(), piece.begin(), piece.begin() + std::ptrdiff_t(end));
        }
        const juce::ScopedLock lock(getCallbackLock());
        m.ram = engine_->ram();
        if (machine.sampleWrites() == m.writes) break;
    }
    return m;
}

bool K2Processor::saveMemory() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (!first_ || unread_ || !engine_ || working_) return true;  // working: the memory of this engine is on its way out
    const bool fresh = engine_->machine().sampleWrites() != packedAt_;
    const Memory m = current(fresh);
    const auto ramFile = file("memory", os_), samplesFile = file("samples", os_);
    bool good = true;
    if (fresh) {  // before the memory: the OS drops what it finds without its samples
        const auto* p = reinterpret_cast<const uint8_t*>(m.samples.data());
        good = m.samples.size() <= 2 ? !samplesFile.exists() || samplesFile.deleteFile()  // the OS's own two words, of its test for RAM
                                     : save(samplesFile, {p, p + m.samples.size() * 2});
        if (good) packedAt_ = m.writes;
    }
    good = save(ramFile, m.ram) && good;
    const juce::String problem = "The memory could not be saved to " + ramFile.getFullPathName();
    if (!good) note_ = problem;
    else if (note_ == problem) note_ = {};
    return good;
}

juce::String K2Processor::os() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    return engine_ ? os_ : juce::String();
}

bool K2Processor::hasOs(const juce::String& os) {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    return there_.contains(os);
}

juce::String K2Processor::addForOther() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    return addForOther_;
}

void K2Processor::setOs(const juce::String& os) {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (!engine_ || working_ || os == os_ || !haveRoms(os)) return;
    if (standalone_) {
        if (!saveMemory()) return;  // the message says why
        reloadSettings();
        settings_.setValue("os", os);
        note_ = {};
        unread_ = false;
    } else {
        if (!held_.count(os_)) held_[os_] = packed();
    }
    wantedOs_ = os;
    start({});
}

void K2Processor::restartMachine() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (!engine_ || working_) return;
    if (wantedOs_ != os_ && haveRoms(wantedOs_)) return setOs(wantedOs_);
    if (!haveRoms(os_)) return;
    saveMemory();
    start(current(true));
}

void K2Processor::eraseMemory() {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    if (!engine_ || working_ || !haveRoms(os_)) return;
    held_.erase(os_);
    wantedOs_ = os_;
    note_ = {};
    unread_ = false;
    if (first_)
        for (const char* kind : {"memory", "samples"}) file(kind, os_).deleteFile();
    start({os_, factoryRam(os_), {}, 0});
}

K2Processor::Memory K2Processor::fromProject(const juce::String& os) {
    Memory m;
    const auto held = held_.find(os);
    if (held == held_.end()) return m;
    const auto ram = unpack(held->second.memory, 0x102000), samples = unpack(held->second.samples, kMostSamples);
    const auto* p = static_cast<const uint8_t*>(ram.getData());
    m.ram.assign(p, p + ram.getSize());
    if (!goodRam(m.ram) || (held->second.samples.isNotEmpty() && (samples.isEmpty() || samples.getSize() > kMostSamples))) return {};
    m.samples = toSamples(samples.getData(), samples.getSize());
    return m;
}

K2Processor::Memory K2Processor::fromFile(const juce::String& os) {
    Memory m;
    if (!standalone_) return m;
    const auto f = file("memory", os), s = file("samples", os);
    m.ram = load(f);
    const Bytes samples = load(s);
    unread_ = (m.ram.empty() && f.getSize() > 0) || (samples.empty() && s.getSize() > 0);
    if (unread_) {
        note_ = (m.ram.empty() ? f : s).getFullPathName() + " could not be read. Changes are not saved until you start the app again or erase the memory.";
        return {};
    }
    if (f.existsAsFile() && !goodRam(m.ram)) {
        const auto aside = [](const juce::File& x) { return x.getSiblingFile(x.getFileName() + ".old").getNonexistentSibling(); };
        const auto old = aside(f);
        unread_ = first_ && ((s.existsAsFile() && !s.moveFileTo(aside(s))) || !f.moveFileTo(old));  // the samples belong to it
        if (unread_) note_ = f.getFullPathName() + " could not be read. Changes are not saved until you start the app again or erase the memory.";
        else note_ = "The memory file was not usable. It is kept as " + (first_ ? old : f).getFileName();
        return {};
    }
    if (!m.ram.empty()) m.samples = toSamples(samples.data(), std::min(samples.size(), kMostSamples));
    return m;
}

K2Processor::Bytes K2Processor::factoryRam(const juce::String& os) {
    if (const auto made = factory_.find(os); made != factory_.end()) return made->second;
    const Bytes ram = load(file("factory", os));
    return goodRam(ram) ? ram : Bytes{};
}

void K2Processor::start(Memory memory) {
    if (working_) return;  // the worker starts it
    reloadSettings();  // another instance may have chosen the folder
    const auto folder = romFolder();
    const auto found = findRoms(folder);
    look(found);
    if (there_.isEmpty()) {
        triedFolder_ = folder.getFullPathName();
        message_ = folder == juce::File() ? juce::String("Choose the folder with the K2000's ROM files.")
                                          : "Not in " + folder.getFullPathName() + ": " + missingText(found);
        return;
    }
    const juce::String requestedOs = memory.os.isNotEmpty() ? memory.os :
                                    wantedOs_.isNotEmpty() ? wantedOs_ : juce::String(kOsVersions[0]);
    if (!there_.contains(requestedOs)) {
        triedFolder_ = folder.getFullPathName();
        message_ = "OS v" + requestedOs + " can't be started. Not in " + folder.getFullPathName() + ": " +
                   missingFor(found, requestedOs).joinIntoString(", ");
        return;
    }
    const juce::String os = requestedOs;
    if (!memory.ram.empty() && memory.os != os) return;  // the project memory belongs to another OS; leave it untouched
    k2::Roms roms;
    for (const auto& [name, data] : found)
        if (auto* slot = k2::app::romSlot(roms, name.toStdString(), os.toStdString())) *slot = data;
    k2::app::emptySockets(roms);
    bool ofProject = false, ofFile = false;
    if (memory.ram.empty()) {
        memory = fromProject(os);
        ofProject = !memory.ram.empty();
    }
    if (memory.ram.empty()) {
        memory = fromFile(os);
        ofFile = !memory.ram.empty();
    }
    if (memory.ram.empty()) memory.ram = factoryRam(os);
    if (memory.ram.empty()) {
        message_ = "First start: setting up the memory. This takes a few seconds.";
        working_ = true;
        if (worker_.get_id() == std::this_thread::get_id()) {
            next_.emplace(std::move(roms), os);
            return;
        }
        if (worker_.joinable()) worker_.join();
        worker_ = std::thread([this, roms = std::move(roms), os]() mutable { makeFactoryRam(std::move(roms), os); });
        return;
    }
    std::string err;
    auto fresh = k2::app::Engine::create(roms, memory.ram, memory.samples, err);
    if (!fresh) {
        message_ = juce::String(err);
        return;
    }
    // What the project or the file has need not be saved again until the OS writes.
    packed_ = ofProject ? held_[os].samples : juce::String();
    packedAt_ = fresh->machine().sampleWrites() - (ofProject || ofFile ? 0 : 1);
    if (ofProject) held_.erase(os);  // the engine holds it now
    if (wantedOs_.isEmpty()) wantedOs_ = os;
    message_ = {};
    os_ = os;
    fresh->prepare(rate_);
    drives_.attach(fresh->machine());
    const juce::ScopedLock engine(engineLock_), callback(getCallbackLock());
    engine_.swap(fresh);
}

void K2Processor::makeFactoryRam(k2::Roms roms, juce::String os) {
    for (;;) {
        std::string err;
        Bytes ram = k2::app::Engine::factoryRam(roms, err);
        if (!ram.empty()) save(file("factory", os), ram);  // if it can't be saved, the next start of the app makes it again
        const std::lock_guard<std::recursive_mutex> lock(stateLock_);
        working_ = false;
        if (ram.empty()) {
            message_ = juce::String(err);
            return;
        }
        factory_[os] = std::move(ram);
        start({});
        if (!next_) return;
        roms = std::move(next_->first);  // the other version was asked for meanwhile
        os = next_->second;
        next_.reset();
    }
}

void K2Processor::prepareToPlay(double rate, int) {
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    rate_ = rate > 0 ? rate : 48000;
    setLatencySamples(k2::app::Engine::latency(rate_));
    if (engine_) {
        const juce::ScopedLock callback(getCallbackLock());
        engine_->prepare(rate_);
    } else {
        start({});
    }
}

bool K2Processor::isBusesLayoutSupported(const BusesLayout& l) const {
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (const auto& set : l.outputBuses)
        if (!set.isDisabled() && set != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void K2Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    const juce::ScopedNoDenormals noDenormals;
    const juce::ScopedLock lock(getCallbackLock());  // the host's wrapper holds it already
    const int frames = audio.getNumSamples();
    if (!engine_) {
        audio.clear();
        midi.clear();
        return;
    }
    in_.clear();
    out_.clear();
    if (!standalone_)
        if (auto* head = getPlayHead())
            if (const auto at = head->getPosition())
                clock_.run(at->getIsPlaying() && at->getPpqPosition() && at->getBpm(), at->getPpqPosition().orFallback(0),
                           at->getBpm().orFallback(0) / 60 / rate_, frames,
                           [this](int frame, const uint8_t* data, int size) { in_.addEvent(data, size, frame); });
    in_.addEvents(midi, 0, -1, 0);

    engine_->setVolume(volume_->load(), float(1 << juce::roundToInt(boost_->load())));
    for (size_t i = 0; i < controls_.size(); ++i)
        engine_->set(k2::Control(i), juce::roundToInt(controls_[i]->load() * (i == size_t(k2::Control::PitchWheel) ? 16383 : 127)));

    int done = 0;
    const auto play = [&](int until) {
        float* out[10] = {};
        for (int bus = 0; bus < getBusCount(false); ++bus)
            for (int side = 0; side < 2 && getBus(false, bus)->isEnabled(); ++side) {
                const int channel = getChannelIndexInProcessBlockBuffer(false, bus, side);
                if (channel < audio.getNumChannels()) out[2 * bus + side] = audio.getWritePointer(channel, done);
            }
        engine_->render(out, until - done);
        if (isNonRealtime()) drives_.finish(engine_->machine());
        engine_->midiOut([&](int frame, const uint8_t* data, int size) { out_.addEvent(data, size, done + frame); });
        done = until;
    };
    const auto render = [&](int until) {
        // Offline, a disk's answer is waited for: in steps this short, so that a load takes the same time, to a millisecond.
        while (done < until) play(isNonRealtime() ? std::min(until, done + 48) : until);
    };
    for (const auto event : in_) {
        render(std::min(event.samplePosition, frames));
        engine_->midi(event.data, event.numBytes);
    }
    render(frames);
    midi.clear();
    midi.addEvents(out_, 0, -1, 0);
}

// Goes on running, so that keys released meanwhile don't hang.
void K2Processor::processBlockBypassed(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    processBlock(audio, midi);
    audio.clear();
}

juce::AudioProcessorEditor* K2Processor::createEditor() { return new Panel(*this); }
bool K2Processor::hasEditor() const { return true; }

K2Processor::Packed K2Processor::packed() {
    const bool fresh = engine_->machine().sampleWrites() != packedAt_;
    const Memory m = current(fresh);
    if (fresh) {  // a second or so for all 64 MB, so only when they have changed
        packed_ = m.samples.size() <= 2 ? juce::String() : pack(m.samples.data(), m.samples.size() * 2, 1);  // 2: the OS's test for RAM
        packedAt_ = m.writes;
    }
    return {pack(m.ram.data(), m.ram.size(), 6), packed_};
}

void K2Processor::getStateInformation(juce::MemoryBlock& to) {
    juce::XmlElement xml("K2000Reborn");
    xml.setAttribute("version", 1);
    xml.addChildElement(params_.copyState().createXml().release());
    xml.addChildElement(drives_.toXml().release());
    if (!standalone_) {
        const std::lock_guard<std::recursive_mutex> lock(stateLock_);
        auto all = held_;
        if (engine_ && !working_ && !all.count(os_)) all[os_] = packed();
        const auto add = [&](const juce::String& os, const Packed& p) {
            for (const auto& [tag, text] : {std::pair<const char*, juce::String>("MEMORY", p.memory), {"SAMPLES", p.samples}}) {
                if (text.isEmpty()) continue;
                auto* e = xml.createNewChildElement(tag);
                e->setAttribute("os", os);
                e->addTextElement(text);
            }
        };
        if (all.count(wantedOs_)) add(wantedOs_, all[wantedOs_]);  // the first one runs when the project is opened
        for (const auto& [os, p] : all)
            if (os != wantedOs_) add(os, p);
    }
    copyXmlToBinary(xml, to);
}

void K2Processor::setStateInformation(const void* data, int size) {
    const auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName("K2000Reborn")) return;
    if (const auto* p = xml->getChildByName(params_.state.getType())) {
        auto state = juce::ValueTree::fromXml(*p);
        if (!standalone_ && !state.getChildWithProperty("id", "boost").isValid())  // an older project sounds as it did
            state.appendChild(juce::ValueTree("PARAM", {{"id", "boost"}, {"value", 0.f}}), nullptr);
        params_.replaceState(state);
    }
    drives_.fromXml(xml->getChildByName("DISKS"));
    if (standalone_) return;
    const std::lock_guard<std::recursive_mutex> lock(stateLock_);
    held_.clear();
    note_ = {};
    const auto* first = xml->getChildByName("MEMORY");
    for (const auto* m : xml->getChildWithTagNameIterator("MEMORY")) held_[m->getStringAttribute("os")].memory = m->getAllSubText();
    for (const auto* e : xml->getChildWithTagNameIterator("SAMPLES"))
        if (const auto held = held_.find(e->getStringAttribute("os")); held != held_.end()) held->second.samples = e->getAllSubText();
    if (!first) return;
    wantedOs_ = first->getStringAttribute("os");
    start({});
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new K2Processor(); }
