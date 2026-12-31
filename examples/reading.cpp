#include <cassert>
#include <functional>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>

struct Start { int id; std::string name; };
struct Cancel { int id; };
using Event = std::variant<Start, Cancel>;
using Catalog = std::unordered_map<int, std::string>;

template<class... F>
struct Match : F... { using F::operator()...; };
template<class... F> Match(F...) -> Match<F...>;

[[nodiscard]] bool apply(Catalog& jobs, const Event& event) {
    return std::visit(Match{
        [&](const Start& start) {
            auto [it, inserted] = jobs.try_emplace(start.id, start.name);
            (void)it;
            return inserted;
        },
        [&](const Cancel& cancel) { return jobs.erase(cancel.id) == 1; }
    }, event);
}

template<class Fn, class... Args>
decltype(auto) call(Fn&& fn, Args&&... args)
    noexcept(std::is_nothrow_invocable_v<Fn, Args...>) {
    return std::invoke(std::forward<Fn>(fn), std::forward<Args>(args)...);
}

int main() {
    Catalog jobs;
    Start request{1,"dock"};
    auto& id = call(&Start::id, request);
    id = 7;
    assert(request.id == 7);
    // Qualify the name to avoid pulling in std::apply through ADL.
    assert(::apply(jobs, request));
    assert(!::apply(jobs, Start{7,"duplicate"}));
    assert(jobs.at(7) == "dock");
    auto args = std::make_tuple(7, 2);
    assert(std::apply(std::plus<>{}, args) == 9);
    assert(::apply(jobs, Cancel{7}));
    assert(!::apply(jobs, Cancel{7}));
}
