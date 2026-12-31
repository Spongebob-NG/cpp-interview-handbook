#include <cassert>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class Pool {
    using Job = std::packaged_task<void()>;
    std::mutex mu;
    std::condition_variable ready;
    std::deque<Job> jobs;
    const std::size_t limit;
    bool closed = false;
    std::vector<std::jthread> workers;
    void work() {
        for (;;) {
            Job job;
            {
                std::unique_lock lock(mu);
                ready.wait(lock, [this]{ return closed || !jobs.empty(); });
                if (jobs.empty()) return;
                job = std::move(jobs.front());
                jobs.pop_front();
            }
            job();
        }
    }
public:
    struct Busy {};
    struct Closed {};
    Pool(std::size_t threads, std::size_t capacity) : limit(capacity) {
        if (!threads || !limit) throw std::invalid_argument("pool size");
        workers.reserve(threads);
        try {
            for (std::size_t i = 0; i < threads; ++i)
                workers.emplace_back([this]{ work(); });
        } catch (...) {
            close();
            throw;
        }
    }
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;
    ~Pool() { close(); }
    void close() {
        {
            std::lock_guard lock(mu);
            closed = true;
        }
        ready.notify_all();
    }
    template<class F> requires std::invocable<std::decay_t<F>&>
    auto submit(F&& fn) {
        using R = std::invoke_result_t<std::decay_t<F>&>;
        std::packaged_task<R()> task(std::forward<F>(fn));
        auto result = task.get_future();
        Job job(std::move(task));
        {
            std::lock_guard lock(mu);
            if (closed) throw Closed{};
            if (jobs.size() >= limit) throw Busy{};
            jobs.push_back(std::move(job));
        }
        ready.notify_one();
        return result;
    }
};

int main() {
    std::promise<void> entered, gate;
    auto started = entered.get_future();
    auto release = gate.get_future();
    Pool p(1, 1);
    auto first = p.submit([&] {
        entered.set_value();
        release.wait();
        return 1;
    });
    started.wait();
    auto second = p.submit([x=std::make_unique<int>(21)]{ return *x * 2; });
    bool busy = false;
    try { p.submit([]{}); } catch (Pool::Busy&) { busy = true; }
    p.close();
    gate.set_value();
    assert(busy && first.get()==1 && second.get()==42);
    bool rejected = false;
    try { p.submit([]{}); } catch (Pool::Closed&) { rejected = true; }
    assert(rejected);
    Pool next(1, 2);
    auto bad = next.submit([]{ throw std::runtime_error("task"); });
    bool caught = false;
    try { bad.get(); } catch (const std::runtime_error&) { caught = true; }
    assert(caught);
    assert(next.submit([]{ return 3; }).get()==3);
}
