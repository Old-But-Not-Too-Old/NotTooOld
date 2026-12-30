// Unfolding panel: modules pushed and brought back.
//   g++ -std=c++11 -O2 -I src tests/PanelFold_test.cpp -o panelfold_test && ./panelfold_test
#include "PanelFold.hpp"
#include <cstdio>
using namespace panelfold;
static int failures = 0, checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::printf("FAIL %d  %s\n", __LINE__, #c); } } while (0)

struct Row {
    std::vector<Item> v;
    Item& at(int64_t id) { for (Item& i : v) if (i.id == id) return i; return v[0]; }
    std::vector<Item> others(int64_t id) { std::vector<Item> o; for (Item& i : v) if (i.id != id) o.push_back(i); return o; }
    void apply(const std::vector<Move>& m) { for (const Move& k : m) at(k.id).x = k.x; }
    bool overlap() { for (Item& a : v) for (Item& b : v) if (a.id != b.id && a.x < b.x + b.w && b.x < a.x + a.w) return true; return false; }
    void open(int64_t id, std::vector<Pushed>& p) { Item& s = at(id); apply(panelfold::open(others(id), s.x, 28, 53, p)); s.w = 53; }
    void close(int64_t id, std::vector<Pushed>& p) { Item& s = at(id); apply(panelfold::close(others(id), s.x, 28, 53, p)); s.w = 28; p.clear(); }
};

int main() {
    std::vector<Pushed> p, q;
    {   // glued on both sides, a small module, a hole, then one out of reach
        Row r{{{1, 0, 10}, {2, 10, 28}, {3, 38, 3}, {4, 41, 28}, {5, 79, 20}, {6, 200, 5}}};
        r.open(2, p);
        CHECK(r.at(1).x == 0 && r.at(3).x == 63 && r.at(4).x == 66 && r.at(5).x == 94 && r.at(6).x == 200 && !r.overlap());
        r.close(2, p);
        CHECK(r.at(3).x == 38 && r.at(4).x == 41 && r.at(5).x == 79 && r.at(6).x == 200 && !r.overlap());
    }
    {   // enough room: nothing moves
        Row r{{{2, 0, 28}, {3, 53, 28}}};
        r.open(2, p); CHECK(p.empty() && r.at(3).x == 53);
        r.close(2, p); CHECK(r.at(3).x == 53);
    }
    for (int order = 0; order < 2; order++) {   // two panels of the row open, closed in both orders
        Row r{{{1, 0, 28}, {2, 28, 28}, {3, 56, 28}, {4, 84, 77}}};
        r.open(1, p); r.open(2, q);
        CHECK(!r.overlap() && r.at(4).x == 134);
        if (order) { r.close(2, q); r.close(1, p); } else { r.close(1, p); CHECK(!r.overlap()); r.close(2, q); }
        CHECK(r.at(2).x == 28 && r.at(3).x == 56 && r.at(4).x == 84);
    }
    for (int order = 0; order < 2; order++) {   // the right one opened first
        Row r{{{1, 0, 28}, {2, 28, 28}, {3, 56, 28}}};
        r.open(2, q); r.open(1, p);
        if (order) { r.close(2, q); CHECK(!r.overlap()); r.close(1, p); } else { r.close(1, p); r.close(2, q); }
        CHECK(r.at(2).x == 28 && r.at(3).x == 56);
    }
    {   // moved by the user: stays there, the others come back
        Row r{{{1, 0, 28}, {2, 28, 10}, {3, 38, 10}, {4, 48, 10}}};
        r.open(1, p); r.at(3).x = 150; r.close(1, p);
        CHECK(r.at(2).x == 28 && r.at(3).x == 150 && r.at(4).x == 48);
    }
    {   // one deleted; one put in the freed place
        Row r{{{1, 0, 28}, {2, 28, 10}, {3, 38, 10}, {4, 300, 5}}};
        r.open(1, p); r.at(2).id = 9; r.at(9).x = 400; r.close(1, p);
        CHECK(r.at(3).x == 38 && r.at(9).x == 400);
        Row s{{{1, 0, 28}, {2, 28, 10}, {3, 38, 10}}};
        s.open(1, p); s.at(1).x = 5; s.close(1, p);      // the panel itself moved over: no overlap in the end
        CHECK(s.at(2).x >= 33);
    }
    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
