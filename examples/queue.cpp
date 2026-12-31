#include <cassert>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

class Queue {
    std::mutex mu;
    std::condition_variable readable, writable;
    std::deque<int> jobs;
    const std::size_t capacity;
    bool closed = false;
public:
    explicit Queue(std::size_t n) : capacity(n) {
        if (!n) throw std::invalid_argument("zero capacity");
    }
    bool push(int id) {
        std::unique_lock lock(mu);
        writable.wait(lock, [this]{ return closed || jobs.size() < capacity; });
        if (closed) return false;
        try { jobs.push_back(id); }
        catch (...) {
            lock.unlock();
            writable.notify_one();
            throw;
        }
        lock.unlock();
        readable.notify_one();
        return true;
    }
    std::optional<int> pop() {
        std::unique_lock lock(mu);
        readable.wait(lock, [this]{ return closed || !jobs.empty(); });
        if (jobs.empty()) return std::nullopt;
        int id = jobs.front();
        jobs.pop_front();
        lock.unlock();
        writable.notify_one();
        return id;
    }
    void close() {
        {
            std::lock_guard lock(mu);
            closed = true;
        }
        readable.notify_all();
        writable.notify_all();
    }
};

int main() {
    Queue q(3);
    std::vector<int> out;
    std::jthread reader([&] {
        while (auto v = q.pop()) out.push_back(*v);
    });
    for (int i = 0; i < 1000; ++i) {
        bool accepted = q.push(i);
        assert(accepted);
    }
    q.close();
    q.close();
    reader.join();
    assert(out.size() == 1000);
    for (int i = 0; i < 1000; ++i) assert(out[i] == i);
    assert(!q.push(1) && !q.pop());
    Queue full(1);
    bool ok = full.push(7);
    assert(ok);
    std::jthread writer([&] { bool sent = full.push(8); assert(!sent); });
    full.close();
    writer.join();
    assert(full.pop() == 7);
    assert(!full.pop());
    Queue empty(1);
    std::jthread waiting([&] { assert(!empty.pop()); });
    empty.close();
    waiting.join();
}
