// Prints the factory sound pool of SeqFM or SeqTwine as JSON, for scripts/mm_sim/SeqGroove_patches.py:
//   {"first": index of the first lockable parameter, "lockables": n, "names": [...], "values": [[...], ...],
//    "params": {"P_X": index, ...}}
// Compiled by that script:  g++ -std=gnu++11 -I src -DSEQ_FM  (or -DSEQ_TWINE)
#include <cstdio>
#if defined(SEQ_FM)
#include "SeqFMFactory.hpp"
using namespace sfm;
#else
#include "SeqTwineFactory.hpp"
using namespace stw;
#endif

int main() {
    SoundPool pool;
    loadFactoryPool(pool);
    std::printf("{\"first\": %d, \"lockables\": %d, \"names\": [", kFirstLockable, kLockables);
    bool firstName = true;
    for (int i = 1; i <= kSlots; i++) {
        const Sound* s = pool.get(i);
        if (!s) break;
        std::printf("%s\"%s\"", firstName ? "" : ", ", s->name);
        firstName = false;
    }
    std::printf("], \"values\": [");
    for (int i = 1; i <= kSlots; i++) {
        const Sound* s = pool.get(i);
        if (!s) break;
        std::printf("%s[", i > 1 ? ", " : "");
        for (int k = 0; k < kLockables; k++) std::printf("%s%d", k ? ", " : "", s->v[k]);
        std::printf("]");
    }
    std::printf("], \"step_params\": %d, \"step_defaults\": [", kStepParams);
    for (int i = 0; i < kStepParams; i++) std::printf("%s%d", i ? ", " : "", def(i).def);
    std::printf("], \"names_of_params\": [");
    for (int p = 0; p < P_COUNT; p++) std::printf("%s\"%s\"", p ? ", " : "", def(p).longName);
    std::printf("]}\n");
    return 0;
}
