#include <algorithm>
#include <cassert>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

class Buffer {
    std::size_t n_;
    std::unique_ptr<int[]> data_;
public:
    explicit Buffer(std::size_t n=0)
        : n_(n), data_(n ? std::make_unique<int[]>(n) : nullptr) {}
    Buffer(const Buffer& rhs) : Buffer(rhs.n_) {
        if (n_) std::copy_n(rhs.data_.get(), n_, data_.get());
    }
    Buffer(Buffer&& rhs) noexcept
        : n_(std::exchange(rhs.n_, 0)), data_(std::move(rhs.data_)) {}
    Buffer& operator=(Buffer rhs) noexcept {
        std::swap(n_, rhs.n_);
        data_.swap(rhs.data_);
        return *this;
    }
    std::size_t size() const noexcept { return n_; }
    int& at(std::size_t i) {
        if (i >= n_) throw std::out_of_range("index");
        return data_[i];
    }
};
static_assert(!std::is_nothrow_copy_assignable_v<Buffer>);
static_assert(std::is_nothrow_move_assignable_v<Buffer>);

template<class T>
class Owner {
    T* p;
public:
    explicit Owner(T* raw=nullptr) noexcept : p(raw) {}
    ~Owner() { delete p; }
    Owner(const Owner&) = delete;
    Owner& operator=(const Owner&) = delete;
    Owner(Owner&& rhs) noexcept : p(rhs.release()) {}
    Owner& operator=(Owner&& rhs) noexcept {
        if (this != &rhs) reset(rhs.release());
        return *this;
    }
    T* release() noexcept { return std::exchange(p, nullptr); }
    void reset(T* raw=nullptr) noexcept {
        if (p != raw) delete std::exchange(p, raw);
    }
    T& operator*() const { return *p; }
    T* operator->() const noexcept { return p; }
    explicit operator bool() const noexcept { return p != nullptr; }
};

struct CopyBomb {
    inline static int live=0, budget=1;
    int value;
    explicit CopyBomb(int x=0) : value(x) { ++live; }
    CopyBomb(const CopyBomb& rhs) : value(rhs.value) {
        if (budget-- == 0) throw std::runtime_error("copy");
        ++live;
    }
    ~CopyBomb() { --live; }
};
int main() {
    Buffer a(3);
    a.at(0) = 5;
    Buffer b(a);
    b.at(0) = 8;
    assert(a.at(0) == 5 && b.at(0) == 8);
    a = std::move(b);
    assert(a.at(0) == 8 && b.size() == 0);
    auto& alias = a;
    a = alias;
    assert(a.at(0) == 8);
    {
        Owner<CopyBomb> x(new CopyBomb(1)), y(new CopyBomb(2));
        y = std::move(x);
        assert(!x && y->value == 1 && CopyBomb::live == 1);
        Owner<CopyBomb> z(y.release());
        assert(!y && (*z).value == 1);
    }
    assert(CopyBomb::live == 0);
    {
        std::vector<CopyBomb> src(3), dst(1);
        dst.front().value = 9;
        bool caught = false;
        try {
            auto tmp = src;
            dst.swap(tmp);
        } catch (const std::runtime_error&) { caught = true; }
        assert(caught && dst.size()==1 && dst.front().value==9);
        assert(CopyBomb::live == 4);
    }
    assert(CopyBomb::live == 0);
}
