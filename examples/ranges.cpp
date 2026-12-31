#include <algorithm>
#include <cassert>
#include <cstddef>
#include <ranges>
#include <span>
#include <vector>

std::size_t first_ge(std::span<const int> a, int key) {
    std::size_t lo = 0, hi = a.size();
    while (lo < hi) {
        auto mid = lo + (hi - lo) / 2;
        if (a[mid] < key) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}
int main() {
    for (int n=0; n<64; ++n) {
        std::vector<int> v;
        for (int i=0; i<n; ++i) v.push_back(i/3);
        for (int k=-1; k<=n+1; ++k) {
            auto expected=std::lower_bound(v.begin(), v.end(), k)-v.begin();
            assert(first_ge(v,k)==static_cast<std::size_t>(expected));
        }
    }
    struct Point { int x, cost; };
    std::vector<Point> points{{1,9},{2,2},{3,5}};
    std::ranges::sort(points, {}, &Point::cost);
    auto cheap = points | std::views::filter([](const Point& p){return p.cost < 6;})
                        | std::views::transform([](const Point& p){return p.x;});
    assert(std::ranges::equal(cheap, std::vector<int>{2,3}));
}
