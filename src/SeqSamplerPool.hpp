// SeqSampler sample pool: 128 slots of 16-bit mono samples in RAM (64 MB in all; stereo files are
// mixed to mono), loaded from WAV files by a loader that works in small slices (called by a thread
// in VCV Rack, by an AsyncThread on the MetaModule). The loader also stores the takes of the
// SAMPLING view (save job: copy into a slot, fades, normalization, WAV file).
// Paths: a file under a sample root (Rack: chosen folder; MetaModule: sdc:/, then usb:/) is stored
// relative to it in the patch and in pool files, so that the same patch finds its samples on both. Slots are swapped atomically; a replaced sample is freed
// only once the audio thread has run twice since (it checks the slot before every read) and no GUI
// reader is active (uiEnter / uiLeave).
// No Rack dependency (tests/SeqSampler_test.cpp). Spec: docs/Specs/SeqSampler_Specs.md sections 7.1, 7.3.
#pragma once
#include "RecorderEngine.hpp"   // WAV parsing / decoding
#include "SeqSamplerParams.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <cctype>
#include <cmath>
#include <cstring>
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
    std::vector<int16_t> data;   // mono
    int frames = 0;
    float rate = 48000.f;
    std::string path, name;      // path empty: not in a file (take whose WAV could not be written)
    float peakMin[kPeakCols], peakMax[kPeakCols];   // whole sample
    size_t bytes() const { return data.size() * sizeof(int16_t); }
    float at(int i) const { return data[(size_t)i] * (1.f / 32768.f); }
    void computePeaks() {
        for (int c = 0; c < kPeakCols; c++) {
            const int a = (int)((int64_t)c * frames / kPeakCols);
            int b = (int)((int64_t)(c + 1) * frames / kPeakCols);
            if (b <= a) b = a + 1;
            int lo = 0, hi = 0;
            for (int i = a; i < b && i < frames; i++) { lo = std::min(lo, (int)data[i]); hi = std::max(hi, (int)data[i]); }
            peakMin[c] = lo * (1.f / 32768.f);
            peakMax[c] = hi * (1.f / 32768.f);
        }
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

// float (full scale 1) -> 16 bits, the inverse of the WAV decoding (x / 32768): exact round trip
inline int16_t toInt16(float x) {
    const long v = std::lround(x * 32768.f);
    return (int16_t)(v < -32768 ? -32768 : v > 32767 ? 32767 : v);
}

// "SS_012.wav" -> 12 (.wav in any case), anything else -> 0
inline int parseTakeNumber(const char* name) {
    if (std::strncmp(name, "SS_", 3) != 0) return 0;
    const char* p = name + 3;
    int n = 0, digits = 0;
    while (*p >= '0' && *p <= '9' && digits < 6) { n = n * 10 + (*p - '0'); ++p; ++digits; }
    if (digits == 0 || !hasWavExtension(p) || std::strlen(p) != 4) return 0;
    return n;
}

// 44-byte header of a mono 16-bit PCM WAV
inline void makeMonoWavHeader(uint8_t* h, uint32_t rate, uint32_t dataBytes) {
    std::memcpy(h, "RIFF", 4);
    rec::putLE32(h + 4, 36 + dataBytes);
    std::memcpy(h + 8, "WAVEfmt ", 8);
    rec::putLE32(h + 16, 16);
    rec::putLE16(h + 20, 1);
    rec::putLE16(h + 22, 1);
    rec::putLE32(h + 24, rate);
    rec::putLE32(h + 28, rate * 2);
    rec::putLE16(h + 32, 2);
    rec::putLE16(h + 34, 16);
    std::memcpy(h + 36, "data", 4);
    rec::putLE32(h + 40, dataBytes);
}

// Writes a mono 16-bit WAV (little-endian host). Returns false on failure (partial file removed, Rack).
inline bool writeMonoWav(const std::string& path, const int16_t* d, int frames, uint32_t rate) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    uint8_t h[44];
    makeMonoWavHeader(h, rate, (uint32_t)frames * 2u);
    bool ok = std::fwrite(h, 1, 44, f) == 44
           && std::fwrite(d, sizeof(int16_t), (size_t)frames, f) == (size_t)frames;
    ok = (std::fclose(f) == 0) && ok;
#if !defined(METAMODULE)                 // the MetaModule API has no unlink: a partial file stays
    if (!ok) std::remove(path.c_str());
#endif
    return ok;
}

// ---- paths
inline std::string normSlashes(std::string p) {
    for (char& c : p) if (c == '\\') c = '/';
    return p;
}
// stored relative to a sample root: no drive / volume ("C:", "sdc:") and no leading slash
inline bool isRelativePath(const std::string& p) {
    return !p.empty() && p[0] != '/' && p[0] != '\\' && p.find(':') == std::string::npos;
}
inline std::string rootDir(const std::string& r) {
    std::string d = normSlashes(r);
    if (!d.empty() && d[d.size() - 1] != '/') d += '/';
    return d;
}
inline bool startsWithNoCase(const std::string& s, const std::string& p) {
    if (s.size() < p.size()) return false;
    for (size_t i = 0; i < p.size(); i++)
        if (std::tolower((unsigned char)s[i]) != std::tolower((unsigned char)p[i])) return false;
    return true;
}
// path as stored: relative to the first root that contains it, else unchanged ("." = the root)
inline std::string toStoredPath(const std::string& path, const std::vector<std::string>& roots) {
    if (path.empty() || isRelativePath(path)) return path;
    const std::string p = normSlashes(path);
    for (const std::string& r : roots) {
        const std::string d = rootDir(r);
        if (d.empty()) continue;
        if (startsWithNoCase(p, d)) { const std::string rel = p.substr(d.size()); return rel.empty() ? "." : rel; }
        if (startsWithNoCase(d, p) && d.size() == p.size() + 1) return ".";   // the root itself, no slash
    }
    return path;
}
// where a stored path may be: if relative, under each root, then as it is (current folder);
// else the path itself
inline std::vector<std::string> pathCandidates(const std::string& stored, const std::vector<std::string>& roots) {
    std::vector<std::string> c;
    if (!isRelativePath(stored)) { c.push_back(stored); return c; }
    for (const std::string& r : roots) {
        const std::string d = rootDir(r);
        if (!d.empty()) c.push_back(stored == "." ? d : d + stored);
    }
    c.push_back(stored);
    return c;
}

// ---- pool files (.sspool): "SSPOOL 1", then one line per slot "<slot 1..128>\t<stored path>"
inline bool writePoolFile(const std::string& path, const std::vector<std::pair<int, std::string>>& e) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fputs("SSPOOL 1\n", f) >= 0;
    for (const auto& x : e) ok = ok && std::fprintf(f, "%d\t%s\n", x.first, x.second.c_str()) > 0;
    return (std::fclose(f) == 0) && ok;
}
inline bool readPoolFile(const std::string& path, std::vector<std::pair<int, std::string>>& e) {
    e.clear();
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return false;
    char line[1100];
    bool ok = std::fgets(line, sizeof(line), f) && !std::strncmp(line, "SSPOOL ", 7);
    while (ok && std::fgets(line, sizeof(line), f)) {
        size_t n = std::strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = 0;
        char* tab = std::strchr(line, '\t');
        if (!tab) continue;
        *tab = 0;
        const int slot = std::atoi(line);
        if (slot >= 1 && slot <= kSlots && tab[1]) e.push_back(std::make_pair(slot, std::string(tab + 1)));
    }
    std::fclose(f);
    return ok;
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

    // ---- save of a take (SAMPLING view). The audio thread fills the request and sets saveState
    // to 1; the loader copies the take (which the audio thread leaves untouched meanwhile), stores
    // it and sets 2; the control layer reads the result and sets 0 again.
    enum SaveResult { SAVE_OK, SAVE_POOL_FULL, SAVE_WRITE_FAILED };
    struct SaveReq { const int16_t* src; int frames; float rate; bool norm; int slot; };   // slot: target, -1 = after the last
    SaveReq saveReq{nullptr, 0, 48000.f, false, -1};
    std::atomic<int> saveState{0};
    int saveResult = SAVE_OK, saveSlot = -1;   // written by the loader before saveState = 2
    char saveName[32] = {};
    // folder of the WAV files (stored form) and sample roots (any non-audio thread, under dirLock);
    // makeDir creates a folder. The loader works on its own copy of the roots.
    SpinLock dirLock;
    std::string recordDir;
    std::vector<std::string> roots, rootsL;
    bool rootsChanged = false;
    bool (*makeDir)(const std::string&) = nullptr;
    void setRecordDir(const std::string& d) { Guard g(dirLock); recordDir = d; }
    std::string getRecordDir() { Guard g(dirLock); return recordDir; }
    void setRoots(const std::vector<std::string>& r) { Guard g(dirLock); roots = r; rootsChanged = true; }
    std::vector<std::string> getRoots() { Guard g(dirLock); return roots; }

    // slots to empty (any thread, also the audio thread: no lock), one bit per slot
    std::atomic<uint32_t> removeMask[kSlots / 32];
    void requestRemove(int i) {
        if (i >= 0 && i < kSlots) removeMask[i / 32].fetch_or(1u << (i % 32));
    }

    Pool() {
        for (int i = 0; i < kSlots; i++) slot[i].store(nullptr);
        for (int k = 0; k < kSlots / 32; k++) removeMask[k].store(0);
    }
    ~Pool() {
        if (f) std::fclose(f);
        if (saveFile) std::fclose(saveFile);
        delete saving;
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
        if (dirLock.tryLock()) {
            if (rootsChanged) { rootsL = roots; rootsChanged = false; }
            dirLock.unlock();
        }
        for (int k = 0; k < kSlots / 32; k++) {
            uint32_t m = removeMask[k].exchange(0);
            for (int b = 0; m; b++, m >>= 1)
                if (m & 1) replace(k * 32 + b, nullptr);
        }
        if (saveState.load(std::memory_order_acquire) == 1 && doSave()) return true;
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
            while (next < kSlots && (slot[next].load() || promised(next) || (saving && next == saveSl))) next++;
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

    void beginLoad(int s, const std::string& stored) {
        if (s < 0 || s >= kSlots) return;
        std::string path = stored;
        for (const std::string& c : pathCandidates(stored, rootsL)) {   // relative: first root that has it
            path = c;
            if ((f = std::fopen(c.c_str(), "rb"))) break;
        }
        if (!f) { fail(2, path); return; }
        if (rec::parseWav(f, wi) != rec::WAV_OK) { std::fclose(f); f = nullptr; fail(2, path); return; }
        const size_t bytes = (size_t)wi.frames * sizeof(int16_t);
        Sample* old = slot[s].load();
        const size_t freed = old ? old->bytes() : 0;
        if (used.load() - freed + bytes > kPoolBytes) { std::fclose(f); f = nullptr; fail(1, path); return; }
        loading = new Sample();
        try {
            loading->data.resize((size_t)wi.frames);
        } catch (...) {
            delete loading; loading = nullptr;
            std::fclose(f); f = nullptr;
            fail(1, path);
            return;
        }
        loading->frames = (int)wi.frames;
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
            const float m = 0.5f * (l + r);   // stereo mixed to mono (l == r for a mono file)
            S.data[fr] = toInt16(m);
            // peaks
            const int c = (int)((uint64_t)fr * kPeakCols / S.frames);
            if (c != col) {
                for (; col < c && col < kPeakCols; col++) { S.peakMin[col] = colMin; S.peakMax[col] = colMax; }
                colMin = colMax = 0.f;
            }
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

    // slot of a saved take: after the highest occupied (or loading, or promised) slot; at the end
    // of the pool, the first free one; -1 if none
    int saveSlotFor() const {
        auto taken = [this](int i) {
            if (slot[i].load()) return true;
            if (loading && loadSlot == i) return true;
            if (promised(i)) return true;
            return false;
        };
        int hi = -1;
        for (int i = 0; i < kSlots; i++) if (taken(i)) hi = i;
        if (hi + 1 < kSlots) return hi + 1;
        for (int i = 0; i < kSlots; i++) if (!taken(i)) return i;
        return -1;
    }

    // next free name SS_nnn.wav of dir
    static std::string nextTakeName(const std::string& dir) {
        int n = 0;
        if (DIR* d = opendir(dir.c_str())) {
            while (struct dirent* e = readdir(d)) n = std::max(n, parseTakeNumber(e->d_name));
            closedir(d);
        }
        char b[24];
        std::snprintf(b, sizeof(b), "SS_%03d.wav", n + 1);
        return b;
    }

    // ---- save job, in short slices like the loading (an AsyncThread must not run long on the
    // MetaModule): COPY (the take is free again after it), NORM, PEAKS, FILE, WRITE (4096 frames
    // per fwrite, retried like Recorder when the card is slow), then the sample is published.
    enum SaveStage { SS_IDLE, SS_COPY, SS_NORM, SS_PEAKS, SS_FILE, SS_WRITE, SS_DONE };
    static const char* saveStageName(int st) {
        static const char* t[] = {"", "COPY", "NORM", "PEAKS", "FILE", "WRITE", "DONE"};
        return t[st < 0 || st > SS_DONE ? 0 : st];
    }
    static constexpr int kSaveChunk = 16384;      // frames per slice (copy, gain)
    static constexpr int kWriteChunk = 4096;      // frames per fwrite
    static constexpr int kPeakColsPerStep = 16;
    static constexpr int kWriteRetries = 4000;    // slices (about 2 s on the MetaModule)
    std::atomic<int> saveStage{SS_IDLE};          // read by the screen and the control layer
    std::atomic<int> saveProgress{0};             // 0..100 within the stage
    SaveReq sr_{nullptr, 0, 48000.f, false, -1};
    Sample* saving = nullptr;
    int savePos = 0, savePk = 0, saveSl = -1, saveRetries = 0;
    float saveGain = 1.f;
    std::string saveDir, savePath;
    FILE* saveFile = nullptr;
    int saveRes = SAVE_OK;

    void saveFinish(int res, int sl) {
        saveResult = res;
        saveSlot = sl;
        saveStage.store(SS_IDLE);
        saveState.store(2, std::memory_order_release);
    }
    void setStage(int st) { saveStage.store(st); saveProgress.store(0); savePos = 0; }
    int pct(int pos, int n) const { return n > 0 ? (int)((int64_t)pos * 100 / n) : 100; }

    // one slice of the save; false if it could not start (folder locked: retry later)
    bool doSave() {
        if (saveStage.load() == SS_IDLE) return saveStart();
        Sample& S = *saving;
        switch (saveStage.load()) {
            case SS_COPY: {
                const int n = std::min(kSaveChunk, sr_.frames - savePos);
                for (int i = 0; i < n; i++) {
                    const int16_t v = sr_.src[savePos + i];
                    S.data[savePos + i] = v;
                    savePk = std::max(savePk, std::abs((int)v));
                }
                savePos += n;
                saveProgress.store(pct(savePos, sr_.frames));
                if (savePos < sr_.frames) return true;
                // 2 ms fades (a few dozen frames)
                const int fade = std::min(S.frames / 2, std::max(1, (int)(0.002f * S.rate)));
                for (int i = 0; i < fade; i++) {
                    const float g = (float)i / fade;
                    S.data[i] = (int16_t)std::lround(S.data[i] * g);
                    S.data[S.frames - 1 - i] = (int16_t)std::lround(S.data[S.frames - 1 - i] * g);
                }
                saveGain = sr_.norm && savePk > 0 ? 0.944061f * 32768.f / savePk : 1.f;   // -0.5 dBFS
                setStage(saveGain != 1.f ? SS_NORM : SS_PEAKS);
                return true;
            }
            case SS_NORM: {
                const int n = std::min(kSaveChunk, S.frames - savePos);
                for (int i = 0; i < n; i++) {
                    int16_t& v = S.data[savePos + i];
                    v = toInt16(v * saveGain * (1.f / 32768.f));
                }
                savePos += n;
                saveProgress.store(pct(savePos, S.frames));
                if (savePos >= S.frames) setStage(SS_PEAKS);
                return true;
            }
            case SS_PEAKS: {
                for (int k = 0; k < kPeakColsPerStep && savePos < kPeakCols; k++, savePos++) {
                    const int c = savePos;
                    const int a = (int)((int64_t)c * S.frames / kPeakCols);
                    int b = (int)((int64_t)(c + 1) * S.frames / kPeakCols);
                    if (b <= a) b = a + 1;
                    int lo = 0, hi = 0;
                    for (int i = a; i < b && i < S.frames; i++) { lo = std::min(lo, (int)S.data[i]); hi = std::max(hi, (int)S.data[i]); }
                    S.peakMin[c] = lo * (1.f / 32768.f);
                    S.peakMax[c] = hi * (1.f / 32768.f);
                }
                saveProgress.store(pct(savePos, kPeakCols));
                if (savePos >= kPeakCols) setStage(SS_FILE);
                return true;
            }
            case SS_FILE: {
                saveRes = SAVE_WRITE_FAILED;
                S.name = "TAKE";
                if (!saveDir.empty()) {
                    if (makeDir) makeDir(saveDir);
                    const std::string name = nextTakeName(saveDir);
                    savePath = rec::joinPath(saveDir, name);
                    S.name = baseNameOf(name);
                    if ((saveFile = std::fopen(savePath.c_str(), "wb"))) {
                        uint8_t h[44];
                        makeMonoWavHeader(h, (uint32_t)std::lround(S.rate), (uint32_t)S.frames * 2u);
                        if (std::fwrite(h, 1, 44, saveFile) == 44) { setStage(SS_WRITE); saveRetries = 0; return true; }
                        std::fclose(saveFile);
                        saveFile = nullptr;
                        removeFile(savePath);
                    }
                }
                setStage(SS_DONE);
                return true;
            }
            case SS_WRITE: {
                const int n = std::min(kWriteChunk, S.frames - savePos);
                const size_t k = std::fwrite(S.data.data() + savePos, sizeof(int16_t), (size_t)n, saveFile);
                savePos += (int)k;
                saveProgress.store(pct(savePos, S.frames));
                if ((int)k < n) {                      // slow or failing card: retry this slice later
                    std::clearerr(saveFile);
                    if (++saveRetries > kWriteRetries) {
                        std::fclose(saveFile);
                        saveFile = nullptr;
                        removeFile(savePath);
                        setStage(SS_DONE);
                    }
                    return true;
                }
                if (savePos < S.frames) return true;
                const bool ok = std::fclose(saveFile) == 0;
                saveFile = nullptr;
                if (ok) { S.path = savePath; saveRes = SAVE_OK; }
                else removeFile(savePath);
                setStage(SS_DONE);
                return true;
            }
            default: {                                 // DONE: publish (the slot may have been taken meanwhile)
                int sl = saveSl;
                if (sl < 0 || slot[sl].load() || (loading && loadSlot == sl) || promised(sl)) sl = saveSlotFor();
                std::snprintf(saveName, sizeof(saveName), "%s", S.name.c_str());
                Sample* sp = saving;
                saving = nullptr;
                if (sl < 0) { delete sp; saveFinish(SAVE_POOL_FULL, -1); return true; }
                replace(sl, sp);
                saveFinish(saveRes, sl);
                return true;
            }
        }
    }

    bool saveStart() {
        if (!dirLock.tryLock()) return false;
        const std::string dir = recordDir;
        dirLock.unlock();
        sr_ = saveReq;
        // folder relative to a root: the first root where it exists
        saveDir = dir;
        const std::vector<std::string> cands = pathCandidates(dir, rootsL);
        if (!cands.empty()) saveDir = cands[0];
        for (const std::string& c : cands)
            if (DIR* d = opendir(c.c_str())) { closedir(d); saveDir = c; break; }
        saveName[0] = 0;
        const bool targetFree = sr_.slot >= 0 && sr_.slot < kSlots && !slot[sr_.slot].load()
                             && !(loading && loadSlot == sr_.slot) && !promised(sr_.slot);
        saveSl = targetFree ? sr_.slot : saveSlotFor();
        const size_t bytes = (size_t)std::max(sr_.frames, 0) * sizeof(int16_t);
        if (saveSl < 0 || sr_.frames < 2 || !sr_.src || used.load() + bytes > kPoolBytes) { saveFinish(SAVE_POOL_FULL, -1); return true; }
        saving = new Sample();
        try {
            saving->data.resize((size_t)sr_.frames);
        } catch (...) {
            delete saving;
            saving = nullptr;
            saveFinish(SAVE_POOL_FULL, -1);
            return true;
        }
        saving->frames = sr_.frames;
        saving->rate = sr_.rate;
        savePk = 0;
        saveRes = SAVE_WRITE_FAILED;
        setStage(SS_COPY);
        return true;
    }
    // the take buffer is no longer read (after COPY): REC and CLEAR may go on
    bool takeInUse() const {
        const int st = saveState.load(), sg = saveStage.load();
        return st == 1 && sg <= SS_COPY;
    }
    static void removeFile(const std::string& p) {
#if !defined(METAMODULE)                 // the MetaModule API has no unlink: a partial file stays
        std::remove(p.c_str());
#else
        (void)p;
#endif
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
