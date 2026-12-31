# 05　类如何维持不变量

[总导航](../README.md) · [上一章](04-values.md)

## 一个最小的资源类

任务执行器打开日志文件后，无论函数正常返回、提前返回还是异常退出，都要关闭一次。把“活着的对象负责释放”写进类型，叫 RAII。资源可以是文件、锁、线程或数据库事务。

```cpp
class Log {
    std::FILE* file_ = nullptr;
public:
    explicit Log(const char* path) : file_(std::fopen(path, "a")) {
        if (!file_) throw std::runtime_error("open failed");
    }
    ~Log() { if (file_) std::fclose(file_); }

    Log(const Log&) = delete;
    Log& operator=(const Log&) = delete;
    Log(Log&& other) noexcept
        : file_(std::exchange(other.file_, nullptr)) {}
    Log& operator=(Log&& other) noexcept {
        if (this != &other) {
            if (file_) std::fclose(file_);
            file_ = std::exchange(other.file_, nullptr);
        }
        return *this;
    }
    bool active() const noexcept { return file_ != nullptr; }
};
```

这里用到 cstdio、stdexcept 和 utility。class 默认 private，struct 默认 public，默认继承权限也相应不同。一个类的成员可以访问同类其他对象的私有成员。普通非静态成员函数里的 `file_` 相当于 `this->file_`。静态成员函数没有 this。const 成员函数通过指向 const 的 this 访问对象，mutable 成员例外。指针成员指向的外部对象不会自动变成 const。

**按执行顺序追一次**　`Log a{"a.log"}; Log b{"b.log"}; b = std::move(a);`

1. 两个对象各自承担一个文件的关闭责任。若第二次打开失败，b 的构造没完成，b 自身的析构不运行，a 在异常展开时关闭。
2. 赋值针对已有对象，所以 b 先关旧文件。exchange 写入 nullptr 并返回旧指针。此后 a 仍能析构、能赋值、active 为假。移动构造没有旧文件需要关闭。
3. 返回 *this 支持链式赋值。逆序销毁时 b 关闭原 a 的文件，a 什么也不做。若用编译器默认的裸指针逐成员移动，两边仍持有同一地址。
4. 示例忽略 fclose 失败。要承诺数据落盘时需要显式提交或关闭并返回错误，及时检查刷新及持久化要求，析构只做兜底。

## 什么时候写零个，什么时候检查五个

拷贝构造、拷贝赋值、移动构造、移动赋值和析构共同决定资源语义。写了析构，隐式移动操作通常就不再声明，右值仍可能绑定到拷贝构造的 const 引用。即便 `~T() = default;` 也属于用户声明。声明移动操作会使隐式声明的拷贝操作被定义为删除。`= default` 请求按语言规则生成，成员本身不可拷贝时仍可能被删。`= delete` 明确禁止选中该操作。

实际业务优先用 std::ofstream、vector 或带删除器的 unique_ptr 做成员，让编译器组合已有语义，这就是零法则。若资源需要值语义，拷贝时应创建独立资源。实现拷贝赋值可以先构造副本，成功后做不抛的 swap，副本析构释放旧资源。这样失败时原值不变，代价是额外空间且可能无法复用容量。

## 初始化列表为什么会埋雷

```cpp
struct Batch {
    std::vector<int> data;
    std::size_t n;
    explicit Batch(std::size_t size) : data(size), n(size) {}
    Batch() : Batch(16) {}
};
```

若改成 `: n(size), data(n)`，仍先构造 data，它会读未初始化的 n。实际顺序是虚基类、直接基类、按声明顺序的成员、函数体。销毁反过来。末行是委托构造，让另一个构造函数完成整对象初始化。引用、无默认构造的成员等通常必须在进入函数体之前就安排好初值。

假设构造先申请裸缓冲区，再创建可能抛异常的索引。即使在析构里 delete 也会漏，因为失败时只回收已构造完的子对象。把缓冲区改为 vector 成员，异常展开就会自动释放。面试时把这个失败路径讲出来，比只说“用智能指针”更有说服力。

---

[总导航](../README.md) · [下一章　从一块内存到一个对象](06-storage.md)
