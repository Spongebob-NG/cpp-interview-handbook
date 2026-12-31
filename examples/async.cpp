#include <cassert>
#include <coroutine>
#include <exception>
#include <future>
#include <stdexcept>
#include <thread>
#include <utility>

struct Step {
    struct promise_type;
    using Handle = std::coroutine_handle<promise_type>;
    struct promise_type {
        Step get_return_object() { return Step{Handle::from_promise(*this)}; }
        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() noexcept {}
        void unhandled_exception() noexcept { std::terminate(); }
    };
    explicit Step(Handle h) : h_(h) {}
    Step(const Step&) = delete;
    Step& operator=(const Step&) = delete;
    ~Step() { if (h_) h_.destroy(); }
    bool advance() {
        if (h_.done()) return false;
        h_.resume();
        return true;
    }
private:
    Handle h_;
};
Step twice(int& n) {
    ++n;
    co_await std::suspend_always{};
    ++n;
}
int run(int value) {
    std::packaged_task<int(int)> calc([](int x) {
        if (x < 0) throw std::invalid_argument("cost");
        return x + 1;
    });
    auto f = calc.get_future();
    std::jthread worker(std::move(calc), value);
    return f.get();
}
int main() {
    assert(run(6) == 7);
    bool caught = false;
    try { run(-1); } catch (const std::invalid_argument&) { caught = true; }
    assert(caught);
    int n = 0;
    auto step = twice(n);
    assert(n == 0);
    assert(step.advance() && n == 1);
    assert(step.advance() && n == 2);
    assert(!step.advance());
}
