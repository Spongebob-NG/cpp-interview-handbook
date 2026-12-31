#include <cassert>
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using Clock = std::chrono::steady_clock;
using Time = Clock::time_point;
struct Ticket {
    int id;
    std::uint64_t seq;
    bool operator==(const Ticket&) const = default;
};
struct Job {
    Ticket key;
    int priority;
    Time deadline;
};
struct Lower {
    bool operator()(const Job& a, const Job& b) const noexcept {
        if (a.priority != b.priority) return a.priority < b.priority;
        return a.key.seq > b.key.seq;
    }
};
enum class Cancel { stale, removed, send_stop, pending };
enum class End { stale, accepted, after_stop };

// One event-loop owner. All operations, including result handling, are serialized.
class Scheduler {
    std::priority_queue<Job, std::vector<Job>, Lower> ready;
    std::unordered_map<int, Job> queued;
    std::optional<Job> active;
    std::uint64_t next = 0;
    bool stopping = false;
public:
    std::optional<Ticket> submit(int id, int priority, Time deadline, Time now) {
        if (deadline <= now || queued.contains(id) || (active && active->key.id == id))
            return std::nullopt;
        if (next == std::numeric_limits<std::uint64_t>::max())
            throw std::overflow_error("ticket sequence exhausted");
        Job job{{id, next++}, priority, deadline};
        queued.emplace(id, job);
        try { ready.push(job); }
        catch (...) { queued.erase(id); throw; }
        return job.key;
    }
    std::optional<Ticket> take(Time now) {
        if (active) return std::nullopt;
        while (!ready.empty()) {
            auto job = ready.top();
            ready.pop();
            auto it = queued.find(job.key.id);
            if (it == queued.end() || it->second.key != job.key) continue;
            queued.erase(it);
            if (job.deadline <= now) continue;
            active = job;
            return job.key;
        }
        return std::nullopt;
    }
    Cancel cancel(Ticket key) {
        if (active && active->key == key) {
            if (stopping) return Cancel::pending;
            stopping = true;
            return Cancel::send_stop;
        }
        auto it = queued.find(key.id);
        if (it == queued.end() || it->second.key != key) return Cancel::stale;
        queued.erase(it);
        return Cancel::removed;
    }
    std::optional<Ticket> poll_timeout(Time now) {
        if (active && !stopping && active->deadline <= now) {
            stopping = true;
            return active->key;
        }
        return std::nullopt;
    }
    End finish(Ticket key) {
        if (!active || active->key != key) return End::stale;
        auto result = stopping ? End::after_stop : End::accepted;
        active.reset();
        stopping = false;
        return result;
    }
    void compact() {
        std::vector<Job> kept;
        kept.reserve(queued.size());
        for (const auto& [id, job] : queued) {
            (void)id;
            kept.push_back(job);
        }
        decltype(ready) fresh(Lower{}, std::move(kept));
        ready.swap(fresh);
    }
    std::size_t heap_size() const { return ready.size(); }
};

int main() {
    using namespace std::chrono_literals;
    Time t{};
    Scheduler s;
    auto old = s.submit(7, 100, t+8s, t).value();
    assert(!s.submit(7, 100, t+8s, t));
    assert(s.cancel(old) == Cancel::removed);
    auto newer = s.submit(7, 1, t+8s, t).value();
    auto a = s.submit(8, 5, t+5s, t).value();
    auto b = s.submit(9, 5, t+8s, t).value();
    assert(s.cancel(old) == Cancel::stale);
    assert(s.take(t) == a);
    assert(!s.take(t));
    assert(s.cancel(a) == Cancel::send_stop);
    assert(s.cancel(a) == Cancel::pending);
    assert(!s.take(t));
    assert(s.finish(a) == End::after_stop);
    assert(s.take(t) == b);
    assert(s.finish(b) == End::accepted);
    assert(s.take(t) == newer);
    assert(s.finish(old) == End::stale);
    assert(!s.poll_timeout(t+7s));
    assert(s.poll_timeout(t+8s) == newer);
    assert(!s.poll_timeout(t+9s));
    assert(s.finish(newer) == End::after_stop);
    assert(s.finish(newer) == End::stale);
    assert(!s.submit(1, 1, t+10s, t+10s));
    auto expired = s.submit(1, 10, t+11s, t+10s).value();
    assert(!s.take(t+11s));
    assert(s.cancel(expired) == Cancel::stale);
    for (int i=0; i<100; ++i) {
        auto k = s.submit(3, 8, t+30s, t+12s).value();
        assert(s.cancel(k) == Cancel::removed);
    }
    auto kept = s.submit(2, 0, t+30s, t+12s).value();
    assert(s.heap_size() == 101);
    s.compact();
    assert(s.heap_size() == 1 && s.take(t+12s) == kept);
    assert(s.finish(kept) == End::accepted);
    assert(!s.take(t+12s));
}
