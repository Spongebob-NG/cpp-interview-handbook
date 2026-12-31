# 03　函数调用到底选谁

[总导航](../README.md) · [上一章](02-borrow.md)

## 调用发生前，有三轮筛选

```cpp
void post(int priority);
void post(double seconds);
void post(const char* name);

short level = 3;
post(level);     // int
post(0);         // int
post(nullptr);   // const char*
post(0.5f);      // double
```

1. 名字查找找到声明。编译器在调用点看不到后面才声明的普通重载。内层同名声明还可能挡住外层的一整组函数。
2. 结合实参数量、默认实参、模板推导和约束排除不可行候选。返回类型通常救不了歧义，不能仅靠返回类型重载普通函数。
3. 比较每个参数的隐式转换序列。常用顺序是精确匹配优于提升，提升优于其他标准转换，标准转换优于用户定义转换，再到省略号。若 A 在一个参数更好，B 在另一个更好，通常没有赢家。

short 到 int 是提升，float 到 double 也是。字面量 0 能作空指针常量，但这里 int 精确匹配胜出。nullptr 有自己的类型 std::nullptr_t。若再添加 `void post(int*);`，nullptr 又会歧义。这时重新考虑给不同语义的操作起不同名字，例如 set_timeout 和 set_priority。

`void f(int, double); void f(double, int);` 对 `f(1,1)` 都要做一次转换，不能按声明顺序挑。`void g(int); void g(int,int=2);` 对 `g(1)` 也有歧义。默认实参由调用点可见声明提供，不属于函数类型。删掉的函数也参与重载决议，最佳匹配为 deleted 时会报错。

## 为什么构造函数也能插进来

```cpp
struct Millis {
    int value;
    explicit Millis(int v) : value(v) {}
    friend bool operator<(Millis a, Millis b) {
        return a.value < b.value;
    }
};
void wait_for(Millis timeout);
// wait_for(200);     // explicit 禁止这次隐式转换
// wait_for({200});   // 复制列表初始化也不能这样用 explicit
// 正确调用放在函数体内：wait_for(Millis{200});
```

`value(v)` 在进入构造函数体之前初始化成员。去掉 explicit，传 int 时就可以隐式构造 Millis。普通隐式转换序列最多包含一次用户定义转换，不能指望编译器一路从 int 转出两个自定义包装类。工程里时间单位优先用 std::chrono。

表达式 `a < b` 可以找到类内定义的非成员友元。原因是实参关联查找 ADL 会考虑实参类型关联的类和命名空间。这也解释了泛型代码为什么常写 `using std::swap; swap(a,b);`。普通查找提供标准版本，ADL 允许类型自己的同名函数参与。写死 `std::swap(a,b)` 会跳过这次 ADL。

## 成员函数有一个容易忽略的调用对象

```cpp
struct Label {
    std::string text;
    const std::string& get() const & { return text; }
    std::string get() && { return std::move(text); }
};
```

`Label x{"map"};` 后，`x.get()` 借出成员，`Label{"odom"}.get()` 调用右值限定版本并返回独立的 string。末尾 const 限制通过 this 的普通写操作，末尾 & 或 && 约束调用对象。返回类型随重载变化，重载成立靠的是成员限定符。

**再追一步**　const 右值仍可能走 const & 版本。若不允许从临时 const 对象借出，增加 `std::string get() const && { return text; }` 或明确删除该重载。返回引用的接口要把调用者能保存多久也设计进去。

运算符重载保留原优先级和元数。前置 ++ 通常改自身并返引用，后置 `operator++(int)` 用占位 int 区分，常先留副本再返回旧值。重载 && 和 || 无法保留内建的短路语义，涉及空指针保护时尤其危险。

---

[总导航](../README.md) · [下一章　推导和移动](04-values.md)
