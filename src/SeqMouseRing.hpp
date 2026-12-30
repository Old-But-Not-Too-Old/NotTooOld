// Events of the mouse and of the computer keyboard, from the UI thread to the audio thread of a Seq*
// module (one writer, one reader). Full (module bypassed): the event is lost. No Rack dependency.
#pragma once
#include <atomic>

template <class E, int N = 256>
struct MouseRing {
    E buf[N];
    std::atomic<int> head{0}, tail{0};
    bool push(const E& e) {
        const int h = head.load(std::memory_order_relaxed), n = (h + 1) % N;
        if (n == tail.load(std::memory_order_acquire)) return false;
        buf[h] = e;
        head.store(n, std::memory_order_release);
        return true;
    }
    bool pop(E& e) {
        const int t = tail.load(std::memory_order_relaxed);
        if (t == head.load(std::memory_order_acquire)) return false;
        e = buf[t];
        tail.store((t + 1) % N, std::memory_order_release);
        return true;
    }
};
