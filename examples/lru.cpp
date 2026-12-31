#include <cassert>
#include <cstddef>
#include <list>
#include <optional>
#include <unordered_map>
#include <utility>

class Lru {
    using List = std::list<std::pair<int,int>>;
    List order;
    std::unordered_map<int, List::iterator> pos;
    std::size_t capacity;
public:
    explicit Lru(std::size_t n) : capacity(n) {}
    Lru(const Lru&) = delete;
    Lru& operator=(const Lru&) = delete;
    std::optional<int> get(int key) {
        auto it = pos.find(key);
        if (it == pos.end()) return std::nullopt;
        order.splice(order.begin(), order, it->second);
        return it->second->second;
    }
    void put(int key, int value) {
        if (!capacity) return;
        auto it = pos.find(key);
        if (it != pos.end()) {
            it->second->second = value;
            order.splice(order.begin(), order, it->second);
            return;
        }
        order.emplace_front(key, value);
        try { pos.emplace(key, order.begin()); }
        catch (...) { order.pop_front(); throw; }
        if (order.size() > capacity) {
            pos.erase(order.back().first);
            order.pop_back();
        }
    }
};
int main() {
    Lru zero(0);
    zero.put(0,1);
    assert(!zero.get(0));
    Lru c(2);
    c.put(1, -1);
    c.put(2, 20);
    assert(c.get(1) == -1);
    c.put(3, 30);
    assert(!c.get(2));
    c.put(1, 10);
    c.put(4, 40);
    assert(!c.get(3) && c.get(1) == 10 && c.get(4) == 40);
}
