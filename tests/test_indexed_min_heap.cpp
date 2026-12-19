// Regression test for the indexed min-heap (src/utils/IndexedMinHeap.hpp).
//
// The heap backs Engine::findPath (A* open set with DecreaseKey), so a wrong
// sift order silently produces suboptimal or missing paths -- an engine run
// would not notice (the NPC still walks). This test hammers the heap with
// random insert/decreaseKey/popMin against an ordered reference (std::multiset)
// and requires every pop to return the true minimum with a coherent item.
// It caught the original siftUp parent/child swap (max-heap) on its first run.
#include "utils/IndexedMinHeap.hpp"

#include <cstdio>
#include <random>
#include <set>
#include <unordered_map>
#include <vector>

using namespace eruption;

namespace {

bool g_fail = false;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        g_fail = true;
    }
}

// Deterministic trace: the pops must come out in true min order even after a
// decreaseKey re-orders the heap (this is exactly where the siftUp bug showed).
void trace() {
    // Items dense em [0, capacity), como o contrato do heap exige.
    IndexedMinHeap<double, int> h(8);
    h.insert(5.0, 0);
    h.insert(10.0, 1);
    h.insert(2.0, 2);
    h.insert(30.0, 3);
    h.insert(50.0, 4);
    h.decreaseKey(3, 1.0); // o item 3 (chave 30) vira o minimo
    const double wantKey[] = {1.0, 2.0, 5.0, 10.0, 50.0};
    const int wantItem[] = {3, 2, 0, 1, 4};
    for (int i = 0; i < 5; ++i) {
        const auto e = h.popMin();
        check(e.first == wantKey[i] && e.second == wantItem[i], "trace pop order");
    }
    check(h.empty(), "trace empty at end");
}

// Randomized: 300k mixed ops against a multiset reference.
void randomized() {
    std::mt19937 rng(20240617);
    std::uniform_int_distribution<int> pick(0, 2);
    std::uniform_real_distribution<double> key(0.0, 1.0e6);
    std::uniform_int_distribution<int> item(0, 4000);

    IndexedMinHeap<double, int> heap(4096);
    std::multiset<std::pair<double, int>> ref;
    std::unordered_map<int, double> cur; // item -> current key, for decreaseKey

    const int kOps = 300000;
    for (int op = 0; op < kOps && !g_fail; ++op) {
        const int choice = pick(rng);
        if (choice == 0 || heap.empty()) {
            const int i = item(rng);
            if (cur.count(i)) continue; // item already in heap: insert would dup
            const double k = key(rng);
            heap.insert(k, i);
            ref.insert({k, i});
            cur[i] = k;
        } else if (choice == 1) {
            const int i = item(rng);
            auto it = cur.find(i);
            if (it == cur.end()) continue;
            const double nk = key(rng);
            if (nk >= it->second) continue; // decreaseKey only lowers
            ref.erase({it->second, i});
            it->second = nk;
            ref.insert({nk, i});
            heap.decreaseKey(i, nk);
        } else {
            const auto e = heap.popMin();
            check(!ref.empty(), "pop on empty ref");
            if (ref.empty()) break;
            const auto r = *ref.begin();
            check(r.first == e.first && r.second == e.second, "pop not the minimum");
            auto it = cur.find(e.second);
            check(it != cur.end() && it->second == e.first, "popped item key mismatch");
            if (it != cur.end()) cur.erase(it);
            ref.erase(ref.begin());
        }
        if ((op % 4096) == 0) {
            check(heap.size() == ref.size(), "size drift");
            check(heap.empty() == ref.empty(), "empty drift");
        }
    }
    // Drain both and require identical order.
    while (!heap.empty() && !g_fail) {
        const auto e = heap.popMin();
        check(!ref.empty(), "drain: ref empty");
        if (ref.empty()) break;
        check(*ref.begin() == std::make_pair(e.first, e.second), "drain order");
        ref.erase(ref.begin());
    }
    std::printf("randomized: %d ops, ref left %zu\n", kOps, ref.size());
}

} // namespace

int main() {
    trace();
    randomized();
    if (g_fail) {
        std::printf("test_indexed_min_heap: FAIL\n");
        return 1;
    }
    std::printf("test_indexed_min_heap: OK (trace + 300k randomized ops, heap always popped the true minimum)\n");
    return 0;
}