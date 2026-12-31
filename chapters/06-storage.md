# 06　从一块内存到一个对象

[总导航](../README.md) · [上一章](05-objects.md)

## 先分开三个时间点

分配到足够且对齐的存储，在其中开始对象生命周期，结束对象生命周期后释放或复用存储。普通局部变量把这些动作放在一起，内存池会刻意拆开。

| 存储期 | 例子 | 容易混淆的点 |
|---|---|---|
| 自动 | 普通局部对象 | 常在栈上，也可能完全放在寄存器或消除 |
| 静态 | 命名空间变量、函数内 static | 函数局部 static 的动态初始化通常首次执行到声明时发生，C++11 起并发初始化有保证，之后的读写另需同步 |
| 线程 | thread_local 缓冲 | 每线程一份，线程池复用线程会保留跨任务状态 |
| 动态 | new 建立的对象 | 局部指针离开作用域并不会自动 delete 所指对象 |

在 Linux 里还会看到代码段、只读数据、已初始化数据、BSS、动态映射区与线程栈。这是装载器、分配器和 OS 的实现视角。malloc 既可能复用已有空闲块，也可能向系统要更多页。free 了内存而 RSS 没立刻下降，不足以证明泄漏。

## new、operator new 和 malloc 分别做了什么

`new T(args)` 是表达式，通常先调用分配函数，再在存储上构造 T。普通抛出式分配失败抛 bad_alloc。构造失败会查找匹配的释放函数清理存储。`new(std::nothrow) T` 的分配失败可以返回空，T 的构造异常仍可能传出。

`::operator new(n)` 直接申请字节存储，不会执行你指定的类构造函数。malloc/free 也不会自动调用用户构造析构。C++20 有对某些隐式生命周期类型的特殊规则，不能据此把 malloc 得到的字节直接当作已构造的 string。

`delete p` 通常先析构再释放。数组用 new[] 配 delete[]，分配器可能额外记录元素个数，标准没有规定记录格式。malloc 配 free，不能混用。delete 空指针是安全的，删完把一个指针置空不能修复其他别名。

```cpp
alignas(std::string) std::byte slot[sizeof(std::string)];
auto* p = std::construct_at(reinterpret_cast<std::string*>(slot), "map");
std::destroy_at(p);
```

C++20，头文件 cstddef、memory、string。alignas 提供地址要求，sizeof 提供容量，construct_at 返回新对象的指针。旧写法是 `::new (static_cast<void*>(slot)) std::string("map")`，见 new 头文件。这里没有单独申请堆块给 string 对象本身，不能 delete p。若中间的业务代码会抛出，要用守卫保证销毁。对象重新构造后优先用新返回的指针，std::launder 只适用于满足条件的已存在对象，无法修复未构造或越界。

## 为什么网络报文不能直接转结构体

```cpp
struct Packet { char tag; std::uint32_t id; char flags; };
```

假定字节 8 位、id 大小和对齐都是 4，常见布局为 tag 在偏移 0，填 3 字节，id 在 4，flags 在 8，尾部再填 3 个字节，合计 12。尾部填充让数组下一元素仍对齐。用 sizeof、alignof 和针对标准布局类型的 offsetof 实测。调整成员顺序可以减少空洞，也可能破坏已有 ABI。

1. 收到的地址可能未对齐，也未在该地址建立 Packet 对象。reinterpret_cast 主要改变解释类型，不会自动设立这些前提。
2. 通过不允许的类型访问对象可能破坏别名规则。可用 char、unsigned char 或 std::byte 检查对象表示。对适合的等大、可平凡复制类型可考虑 C++20 bit_cast，仍要保证目标表示有效。
3. 填充字节和字节序不属于协议。不要把 memcmp 当一般对象相等判断，更不能 memcpy 一个 vector 当深拷贝。应先检查长度，再按协议偏移逐字段解码。

**性能追问**　每帧创建大量小对象怎么减少分配？先统计分配次数。可预留 vector 容量，或用 C++17 的 std::pmr::monotonic_buffer_resource 给一帧中的 pmr 容器集中供内存。单次释放通常不回收该块，先销毁依赖它的容器，再整体 release。只 clear 不够，容器可能仍持有容量。若超限不得向上游分配，用 null_memory_resource 作上游并设计失败策略。

---

[总导航](../README.md) · [下一章　给每份资源指定负责人](07-ownership.md)
