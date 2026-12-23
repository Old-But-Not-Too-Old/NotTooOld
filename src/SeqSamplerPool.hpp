// SeqSampler sample pool: 128 slots of 16-bit mono or stereo samples in RAM (64 MB in all),
// loaded from WAV files by a loader that works in small slices (called by a thread in VCV Rack,
// by an AsyncThread on the MetaModule). Slots are swapped atomically; a replaced sample is freed
// only once the audio thread has run twice since (it checks the slot before every read) and no GUI
// reader is active (uiEnter / uiLeave).
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md section 7.1.
#pragma once
#include "RecorderEngine.hpp"   // WAV parsing / decoding
#include "SeqSamplerParams.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cctype>
#include <string>
#include <vector>
#if defined(METAMODULE)
#include "filesystem/dirent.h"
#else
#include <dirent.h>
#endif

namespace ss {

constexpr size_t kPoolBytes = 64u * 1024u * 1024u;
constexpr int kPeakCols = 240;

struct Sample {
    std::vector<int16_t> data;   // interleaved if stereo
    int frames = 0;
    int channels = 1;
    float rate = 48000.f;
    std::string path, name;
    float peakMin[kPeakCols], peakMax[kPeakCols];   // mono (L+R)/2, whole sample
    size_t bytes() const { return data.size() * sizeof(int16_t); }
    // sample i of channel c (c = 1 reads the left channel of a mono sample)
    float at(int i, int c) const {
        return data[(size_t)i * channels + (channels > 1 ? c : 0)] * (1.f / 32768.f);
    }
};

inline bool hasWavExtension(const std::string& n) {
    if (n.size() < 4) return false;
    std::string e = n.substr(n.size() - 4);
    for (char& c : e) c = (char)std::tolower((unsigned char)c);
    return e == ".wav";
}

inline std::string baseNameOf(const std::string& path) {
    const size_t i = path.find_last_of("/\\");
    std::string b = i == std::string::npos ? path : path.substr(i + 1);
    if (hasWavExtension(b)) b = b.substr(0, b.size() - 4);
    return b;
}

// Minimal lock: the loader only try-locks (on the MetaModule it may interrupt the GUI thread
// that holds the lock), the other threads wait.
struct SpinLock {
    std::atomic_flag f = ATOMIC_FLAG_INIT;
    bool tryLock() { return !f.test_and_set(std::memory_order_acquire); }
    void lock() { while (f.test_and_set(std::memory_order_acquire)) {} }
    void unlock() { f.clear(std::memory_order_release); }
};
struct Guard {
    SpinLock& l;
    explicit Guard(SpinLock& x) : l(x) { l.lock(); }
    ~Guard() { l.unlock(); }
};

struct Pool {
    std::atomic<Sample*> slot[kSlots];
    std::atomic<uint32_t> audioRuns{0};   // incremented by the audio thread at each process()
    std::atomic<int> uiReaders{0};        // GUI threads reading samples (screen, patch save)

    // ---- jobs (any thread -> loader)
    struct Job { int kind; int slot; std::string path; };   // kind: 0 file into slot, 1 folder, 2 clear all
    SpinLock jobLock;
    std::vector<Job> jobs;
    std::atomic<int> sharedCount{0};
    std::vector<Job> local;      // loader only: files of a folder

    // ---- loader state (loader thread only)
    struct Retired { Sample* s; uint32_t run; };
    std::vector<Retired> retired;
    FILE* f = nullptr;
    rec::WavInfo wi;
    Sample* loading = nullptr;
    int loadSlot = -1;
    uint32_t done = 0;           // frames decoded
    int col = 0;                 // current peak column
    float colMin = 0.f, colMax = 0.f;
    std::vector<uint8_t> buf;

    // ---- status (read by the screen)
    std::atomic<int> pending{0};      // files waiting
    std::atomic<int> current{-1};     // slot being loaded
    std::atomic<size_t> used{0};      // bytes in the pool
    std::atomic<int> lastError{0};    // 0, 1 pool full, 2 bad file
    char lastErrorName[48] = {};

    Pool() {
        for (int i = 0; i < kSlots; i++) slot[i].store(nullptr);
    }
    ~Pool() {
        if (f) std::fclose(f);
        delete loading;
        for (int i = 0; i < kSlots; i++) delete slot[i].load();
        for (auto& r : retired) delete r.s;
    }

    // audio thread: sample of slot i (1-based as in the SMPL parameter; 0 = none)
    const Sample* get(int smpl) const {
        if (smpl < 1 || smpl > kSlots) return nullptr;
        return slot[smpl - 1].load(std::memory_order_acquire);
    }

    // ---- requests (any non-audio thread)
    void requestFile(int slotIndex, const std::string& path) { addJob(Job{0, slotIndex, path}); }
    void requestFolder(const std::string& dir) { addJob(Job{1, -1, dir}); }
    void requestClear() { addJob(Job{2, -1, std::string()}); }
    void addJob(const Job& j) {
        Guard g(jobLock);
        jobs.push_back(j);
        sharedCount.store((int)jobs.size());
        pending.store((int)(jobs.size() + local.size()));
    }
    int firstFree(int from = 0) const {
        for (int i = from; i < kSlots; i++) if (!slot[i].load()) return i;
        return -1;
    }

    // ---- loader: one slice of work; returns true if there is more to do
    bool step() {
        freeRetired();
        if (loading) return continueLoad();
        Job j;
        if (!local.empty()) {                 // files of a folder being loaded
            j = local.front();
            local.erase(local.begin());
        } else {
            if (sharedCount.load() == 0) return !retired.empty();
            if (!jobLock.tryLock()) return true;  // a request is being added: next time
            if (jobs.empty()) { jobLock.unlock(); return !retired.empty(); }
            j = jobs.front();
            jobs.erase(jobs.begin());
            sharedCount.store((int)jobs.size());
            jobLock.unlock();
        }
        pending.store(sharedCount.load() + (int)local.size());
        if (j.kind == 2) {
            for (int i = 0; i < kSlots; i++) replace(i, nullptr);
        } else if (j.kind == 1) {
            listFolder(j.path);
        } else {
            beginLoad(j.slot, j.path);
        }
        return true;
    }

    void listFolder(const std::string& dir) {
        std::vector<std::string> names;
        if (DIR* d = opendir(dir.c_str())) {
            while (struct dirent* e = readdir(d)) {
                const std::string n = e->d_name;
                if (n.empty() || n[0] == '.' || !hasWavExtension(n)) continue;
                names.push_back(n);
            }
            closedir(d);
        }
        std::sort(names.begin(), names.end());
        int next = 0;
        for (const std::string& n : names) {
            // free slots, skipping the ones already promised to earlier files
            while (next < kSlots && (slot[next].load() || promised(next))) next++;
            if (next >= kSlots) { fail(1, n); break; }
            local.push_back(Job{0, next++, rec::joinPath(dir, n)});
        }
        pending.store(sharedCount.load() + (int)local.size());
    }
    bool promised(int s) const {
        for (const Job& j : local) if (j.kind == 0 && j.slot == s) return true;
        return false;
    }

    void fail(int code, const std::string& path) {
        lastError.store(code);
        std::snprintf(lastErrorName, sizeof(lastErrorName), "%s", baseNameOf(path).c_str());
    }

    void beginLoad(int s, const std::string& path) {
        if (s < 0 || s >= kSlots) return;
        f = std::fopen(path.c_str(), "rb");
        if (!f) { fail(2, path); return; }
        if (rec::parseWav(f, wi) != rec::WAV_OK) { std::fclose(f); f = nullptr; fail(2, path); return; }
        const int ch = wi.channels > 1 ? 2 : 1;
        const size_t bytes = (size_t)wi.frames * ch * sizeof(int16_t);
        Sample* old = slot[s].load();
        const size_t freed = old ? old->bytes() : 0;
        if (used.load() - freed + bytes > kPoolBytes) { std::fclose(f); f = nullptr; fail(1, path); return; }
        loading = new Sample();
        try {
            loading->data.resize((size_t)wi.frames * ch);
        } catch (...) {
            delete loading; loading = nullptr;
            std::fclose(f); f = nullptr;
            fail(1, path);
            return;
        }
        loading->frames = (int)wi.frames;
        loading->channels = ch;
        loading->rate = (float)wi.sampleRate;
        loading->path = path;
        loading->name = baseNameOf(path);
        loadSlot = s;
        done = 0;
        col = 0;
        colMin = colMax = 0.f;
        current.store(s);
    }

    // decodes up to 16384 frames
    bool continueLoad() {
        const uint32_t chunk = 16384;
        const uint32_t n = std::min(chunk, wi.frames - done);
        buf.resize((size_t)n * wi.blockAlign);
        const size_t got = std::fread(buf.data(), wi.blockAlign, n, f);
        Sample& S = *loading;
        for (uint32_t i = 0; i < got; i++) {
            float l, r;
            rec::decodeFrame(buf.data() + (size_t)i * wi.blockAlign, wi, l, r);
            const uint32_t fr = done + i;
            auto q = [](float x) { x = x < -1.f ? -1.f : x > 1.f ? 1.f : x; return (int16_t)std::lround(x * 32767.f); };
            if (S.channels == 2) { S.data[2 * (size_t)fr] = q(l); S.data[2 * (size_t)fr + 1] = q(r); }
            else S.data[fr] = q(l);
            // peaks
            const int c = (int)((uint64_t)fr * kPeakCols / S.frames);
            if (c != col) {
                for (; col < c && col < kPeakCols; col++) { S.peakMin[col] = colMin; S.peakMax[col] = colMax; }
                colMin = colMax = 0.f;
            }
            const float m = 0.5f * (l + r);
            colMin = std::min(colMin, m);
            colMax = std::max(colMax, m);
        }
        done += (uint32_t)got;
        if (got < n || done >= wi.frames) {
            for (; col < kPeakCols; col++) { S.peakMin[col] = colMin; S.peakMax[col] = colMax; colMin = colMax = 0.f; }
            if (done < wi.frames) {                // truncated file: keep what was read
                S.frames = (int)done;
                if (S.frames < 2) { delete loading; loading = nullptr; std::fclose(f); f = nullptr; current.store(-1); return true; }
            }
            std::fclose(f);
            f = nullptr;
            Sample* s = loading;
            loading = nullptr;
            replace(loadSlot, s);
            current.store(-1);
        }
        return true;
    }

    // publishes s in slot i (nullptr = empty); the old sample is freed later
    void replace(int i, Sample* s) {
        Sample* old = slot[i].exchange(s, std::memory_order_acq_rel);
        size_t u = used.load();
        if (s) u += s->bytes();
        if (old) {
            u -= old->bytes();
            retired.push_back(Retired{old, audioRuns.load()});
        }
        used.store(u);
    }
    // GUI side: hold samples between uiEnter() and uiLeave() (no sample is freed meanwhile)
    void uiEnter() { uiReaders.fetch_add(1); }
    void uiLeave() { uiReaders.fetch_sub(1); }

    void freeRetired() {
        if (retired.empty() || uiReaders.load() > 0) return;
        const uint32_t now = audioRuns.load();
        for (size_t i = 0; i < retired.size();) {
            if (now - retired[i].run >= 2) { delete retired[i].s; retired.erase(retired.begin() + i); }
            else i++;
        }
    }

    // loads everything now (tests, or a loader without thread)
    void runAll(bool audioStopped = true) {
        for (int guard = 0; guard < 100000000; guard++) {
            if (audioStopped) audioRuns.fetch_add(2);
            if (!step()) break;
        }
    }
};

}  // namespace ss
