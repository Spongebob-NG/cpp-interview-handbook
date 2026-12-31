#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

template<class T, std::size_t Limit = 8>
class Batch {
    std::vector<T> items;
public:
    using value_type = T;
    template<class... Args>
    T& add(Args&&... args);
    const T& first() const { return items.at(0); }
};
template<class T, std::size_t Limit>
template<class... Args>
T& Batch<T, Limit>::add(Args&&... args) {
    if (items.size() >= Limit) throw std::length_error("full");
    return items.emplace_back(std::forward<Args>(args)...);
}
template<class C>
typename C::value_type copy_first(const C& c) { return c.first(); }

int main() {
    Batch<std::string, 2> b;
    auto snapshot = b.add(3, 'x');
    b.add("second");
    assert(snapshot == "xxx" && copy_first(b) == snapshot);
    bool full = false;
    try { b.add("overflow"); } catch (const std::length_error&) { full = true; }
    assert(full && b.first() == "xxx");
}
