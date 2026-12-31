# 10　编译期选择

[总导航](../README.md) · [上一章](09-templates.md)

## 目标：只有支持 size 的对象才能调用

假设日志函数要记录批次大小。模板报错时先判断失败发生在候选选择还是函数体实例化。

```cpp
template<class T, class = void>
struct HasSize : std::false_type {};

template<class T>
struct HasSize<T, std::void_t<decltype(std::declval<const T&>().size())>>
    : std::true_type {};

template<class T, std::enable_if_t<HasSize<T>::value, int> = 0>
auto measure(const T& x) { return x.size(); }
```

1. `declval<const T&>()` 只在不求值的上下文里模拟一个引用，免去默认构造 T。decltype 检查在常量引用上调用 size 形成的表达式。
2. 表达式合法时，void_t 把结果映射成 void，偏特化匹配默认第二参数。失败时这条偏特化退出，留下 false_type。只有非 const size 的对象过不了检测。
3. enable_if_t 条件为真才提供 int 类型，于是匿名的非类型模板参数可以默认取 0。否则代换失败，重载候选被排除。这是 SFINAE 的常见用法。没有其他候选时调用仍然报错。
4. 若签名完全不检查，函数体里才发现 `x.size()` 非法，通常已经太迟。SFINAE 只覆盖代换的直接上下文，深层实例化触发的错误也可能是硬错误。

## C++20 把条件放到接口里

```cpp
template<class T>
concept Sized = requires(const T& x) {
    { x.size() } -> std::convertible_to<std::size_t>;
};
template<Sized T>
auto count_of(const T& x) { return x.size(); }

template<class T>
concept ResettableBatch = Sized<T> && requires(T& x) { x.clear(); };
```

requires 表达式描述“写下这些表达式是否合法”，不会真的创建对象或清空容器。复合要求还检查结果是否可转。相比上一段多了返回值约束。若两个同名重载分别要求 Sized 和 ResettableBatch，后者复用了同一原子约束，满足两者时可以选更强版本。把两段看似等价的条件各抄一遍，编译器未必认为其中一个涵盖另一个。概念能检查形式，无法证明使用者真的遵守复杂度或排序公理。

如果所有类型都允许调用，只是实现要分支，可以写：

```cpp
template<class T>
std::size_t hint(const T& x) {
    if constexpr (Sized<T>) return x.size();
    else return 0;
}
```

实例化时丢弃不适用的分支。普通 if 即使优化后删掉分支，编译期仍要求两边能编译。if constexpr 也不允许随意写语法错误。`std::is_same_v` 直接取布尔值，`std::remove_reference_t` 取类型。要连顶层 const 一起去掉可用 C++20 remove_cvref_t，decay_t 还模拟按值传递的数组与函数退化。

## 编译期计算不等于所有调用都发生在编译期

```cpp
constexpr int square(int x) { return x*x; }
consteval int slots(int n) { return 1 << n; } // 调用方保证 n 在 0..12
constexpr int cap = slots(6);
constinit int active = 0;                    // 命名空间作用域
static_assert(cap == 64 && square(3) == 9);
```

square 可接受运行期值。constexpr 变量要求常量表达式初始化，const 局部整数也可以从网络读入，未必是常量表达式。C++20 consteval 规定立即调用的常量求值要求，constinit 要求静态或线程存储期变量做静态初始化，active 以后还能写。宏没有类型检查，`SQUARE(i++)` 若文本展开两次会重复求值。

## 什么时候看到一个类继承以自己为参数的模板

```cpp
template<class Derived>
struct Step {
    void run() { static_cast<Derived&>(*this).tick(); }
};
struct Local : Step<Local> { void tick() {} };
```

Local 完整对象包含 Step<Local> 子对象。调用 `Local{}.run()` 时通过约定转回 Local，在编译期绑定 tick。这叫 CRTP。若有人单独构造 Step<Local> 调用 run，向下转换前提就破坏了。可限制基类构造权限并友元指定 Derived。若只需要调用 tick，一个受约束的自由函数往往更简单。

读错误的顺序：从自己触发实例化的调用点提取 T，再找第一处失败表达式，单独写 static_assert 验证类型和概念。最后再判断需要修改传参、约束还是算法。

---

[总导航](../README.md) · [下一章　从闭包到任务队列](11-callbacks.md)
