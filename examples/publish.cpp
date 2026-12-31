#include <atomic>
#include <cassert>
#include <thread>
#include <vector>
struct Slot {
    int payload = 0;
    std::atomic<bool> ready{false};
};
void publish(Slot& s) {
    s.payload = 42;
    s.ready.store(true, std::memory_order_release);
    s.ready.notify_all();
}
int consume(Slot& s) {
    s.ready.wait(false, std::memory_order_acquire);
    return s.payload;
}
void record(std::atomic<int>& peak, int value) {
    int old = peak.load(std::memory_order_relaxed);
    while (old < value && !peak.compare_exchange_weak(old, value,
           std::memory_order_relaxed, std::memory_order_relaxed)) {}
}
int main() {
    Slot s;
    std::atomic<int> peak{0};
    std::vector<std::jthread> workers;
    for (int i=1; i<=8; ++i) {
        workers.emplace_back([&, i] {
            int val = consume(s);
            assert(val == 42);
            record(peak, i);
        });
    }
    publish(s);
    for (auto& t: workers) t.join();
    assert(peak.load() == 8);
}
