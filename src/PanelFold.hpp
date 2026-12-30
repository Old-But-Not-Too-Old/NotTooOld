// A panel that unfolds to the right in the rack (VCV Rack): which modules of the row move, and where.
//   - open: the modules on the right are pushed just as far as needed (empty space is used first);
//     those on the left never move;
//   - close: each module pushed comes back by the same distance, unless the user moved it meanwhile:
//     it must still be glued to what precedes it, or be where opening had put it.
// Positions and widths in HP; no Rack dependency (tests/PanelFold_test.cpp).
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace panelfold {

struct Item { int64_t id; int x, w; };                 // a module of the same row
struct Move { int64_t id; int x; };                    // new position
struct Pushed { int64_t id; int dx, rel; };            // pushed by dx, then at rel from the left of the panel

inline bool byX(const Item& a, const Item& b) { return a.x < b.x; }

// items: the other modules of the row; x, w0, w1: position and widths of the panel, folded and open
inline std::vector<Move> open(std::vector<Item> items, int x, int w0, int w1, std::vector<Pushed>& pushed) {
    std::vector<Move> moves;
    pushed.clear();
    std::sort(items.begin(), items.end(), byX);
    int right = x + w1;
    for (const Item& it : items) {
        if (it.x < x + w0) continue;
        if (it.x >= right) break;
        moves.push_back(Move{it.id, right});
        pushed.push_back(Pushed{it.id, right - it.x, right - x});
        right += it.w;
    }
    return moves;
}

inline std::vector<Move> close(const std::vector<Item>& items, int x, int w0, int w1, const std::vector<Pushed>& pushed) {
    struct Back { Item it; int to; };
    std::vector<Back> back;
    std::vector<Item> fixed;
    int right = x + w1;
    for (const Pushed& p : pushed)
        for (const Item& it : items)
            if (it.id == p.id && it.x > x && (it.x == right || it.x == x + p.rel)) {
                back.push_back(Back{it, it.x - p.dx});
                right = it.x + it.w;
            }
    for (const Item& it : items) {
        bool moving = false;
        for (const Back& b : back) moving = moving || b.it.id == it.id;
        if (!moving) fixed.push_back(it);
    }
    std::vector<Move> moves;
    int from = x + w0;
    for (const Back& b : back) {                        // left to right
        bool ok = b.to >= from;
        for (const Item& f : fixed) ok = ok && !(b.to < f.x + f.w && f.x < b.to + b.it.w);
        if (ok) { moves.push_back(Move{b.it.id, b.to}); from = b.to + b.it.w; }
        else { fixed.push_back(b.it); from = std::max(from, b.it.x + b.it.w); }
    }
    return moves;
}

}  // namespace panelfold
