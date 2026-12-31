#include <cassert>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

int pick(const std::string&) { return 1; }
int pick(std::string&&) { return 2; }

template<class T>
int relay(T&& arg) { return pick(std::forward<T>(arg)); }

struct Fixed {
    Fixed() = default;
    Fixed(const Fixed&) = delete;
    Fixed(Fixed&&) = delete;
};
Fixed make_fixed() { return Fixed{}; }

int main() {
    std::vector<int> u(3,9), v{3,9};
    assert(u.size() == 3 && v.size() == 2);
    std::string s = "map";
    std::string&& r = std::move(s);
    static_assert(std::is_same_v<decltype(r), std::string&&>);
    static_assert(std::is_same_v<decltype((r)), std::string&>);
    assert(relay(r) == 1);
    assert(relay(std::move(r)) == 2);
    assert(s == "map"); // pick only binds a reference
    const auto& cr = s;
    assert(relay(std::move(cr)) == 1);
    [[maybe_unused]] auto obj = make_fixed();
}
