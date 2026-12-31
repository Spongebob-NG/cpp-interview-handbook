# 09　拆开项目里的模板

[总导航](../README.md) · [上一章](08-dispatch.md)

## 用了模板的类，前面都要写 template 吗

```cpp
class Route {
    std::vector<int> ids;
public:
    template<class F>
    void visit(F f) const { for (int id : ids) f(id); }
};
```

Route 的成员类型已确定，它是普通类。visit 接受尚未确定的可调用类型，只有它是模板。`Route r; r.visit([](int){});` 通过实参推导 F。lambda 有编译器生成的独特类型，无须手写类型名。

现在把元素类型和最大长度一起参数化。

```cpp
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
```

- 在此处 class T 和 typename T 等价。Limit 是非类型模板参数，值在编译期确定，`Batch<int,4>` 和 `Batch<int,8>` 是不同类型。默认值只在声明处写一次。
- 类外第一行给出外层参数，第二行给出成员模板自己的参数。`Batch<T, Limit>::` 说明定义属于哪一个类。普通成员移到类外只需第一行。
- `Batch<std::string,2> b; b.add(3,'x');` 推导出两个参数，展开后近似 `items.emplace_back(std::forward<int>(args0), std::forward<char>(args1))`。直接选择字符串的计数、字符构造，得到 "xxx"。C++17 起 emplace_back 返回新元素引用。下一次 add 仍可能扩容，Limit 不等于 reserve。
- class... Args 声明类型包，args 是形参包。展开位置决定重复哪个表达式。`sizeof...(Args)` 给参数个数。`(consume(args), ...);` 是 C++17 逗号折叠，普通内建逗号保证顺序；`(0 + ... + args)` 空包返回 0。

## 推导失败从哪里查

```cpp
template<class T> T smaller(T x, T y) { return y < x ? y : x; }
// smaller(1, 2.5);        // 两处分别推得 int 和 double
// smaller<double>(1,2.5); // 已固定 T，1 可以转换
```

模板实参推导不主动帮你在冲突结果之间选公共类型。裸花括号通常没有可直接推导的类型，`b.add({1,2})` 也可能失败。明确构造实参或专门提供 initializer_list 接口。C++17 的 `std::pair p{1, 2.5};` 则使用类模板实参推导 CTAD，通过构造函数或推导指引确定 pair<int,double>。别把函数推导和 CTAD 混为一次过程。

```cpp
template<class C>
typename C::value_type copy_first(const C& c) {
    return c.first();
}
template<class Decoder>
auto parse(Decoder& d) {
    return d.template read<int>();
}
```

编译模板定义时未必知道 C::value_type 是类型还是数据，typename 明确它是类型。read 依赖 d 的类型，template 让解析器知道后面的 < 开始模板实参。新标准在部分上下文免写 typename。非依赖名字通常在定义时就要找到，依赖调用在实例化阶段还要考虑 ADL。不要指望后面才声明的任意重载都能被找到。

## 特化、重载、实例化分别解决什么

```cpp
template<class T> struct Kind { static constexpr int id = 0; };
template<class U> struct Kind<U*> { static constexpr int id = 1; };
template<> struct Kind<char*> { static constexpr int id = 2; };
```

Kind<double> 走主模板，Kind<int*> 匹配一族指针的偏特化，Kind<char*> 用全特化。`Kind<const char*>` 呢？仍是 1，指向 const char 与指向 char 不同。函数模板不能偏特化，常用重载或约束。模板模板参数如 `template<template<class> class Wrapper, class T>` 则接收模板本身，在内部写 Wrapper<T>。

写下 `Batch<int>` 并不表示所有成员函数体立刻生成机器码。通常在需要完整类型或用到具体操作时才实例化。因此项目常把定义放头文件或由头文件包含 .tpp。若类型集合封闭，可在头文件 `extern template class Batch<int,8>;`，在有定义的一个源文件 `template class Batch<int,8>;`。成员模板 add 的具体参数组合还要另行处理。仅把实现移入 cpp，调用端常出现未定义引用。

[实验](../examples/generic.cpp) 在满容量时验证异常路径。把第一次插入改成 `b.add("single")` 并调整预期字符串，看包长度如何变，尝试在类外定义漏掉第二行 template，再从首条错误还原作用域。

---

[总导航](../README.md) · [下一章　编译期选择](10-constraints.md)
