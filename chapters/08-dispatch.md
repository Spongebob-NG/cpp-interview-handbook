# 08　多态与布局

[总导航](../README.md) · [上一章](07-ownership.md)

## 先猜这个调用传了几次重试

```cpp
struct Planner {
    virtual ~Planner() = default;
    virtual int run(int retries = 1) const = 0;
    void reset() {}
};
struct Grid final : Planner {
    int run(int retries = 3) const override { return 10 + retries; }
    using Planner::reset;
    void reset(int) {}
};
Grid grid;
Planner& p = grid;
```

`p.run()` 得到 11，`grid.run()` 得到 13。分两步读。编译期用静态类型查找声明、检查访问、选择重载并填入默认实参。随后未限定的虚调用根据动态类型选择最终覆盖函数。建议把默认值放到唯一的非虚入口，再调用没有默认值的虚实现，避免同一对象行为随引用类型变化。

`= 0` 声明纯虚函数，有尚未实现的纯虚操作的类是抽象类。纯虚函数也可以有类外定义，纯虚析构仍需提供定义。override 要求确实覆盖，漏写 const 会被发现。final 用于类可禁止派生，用于虚函数可禁止继续覆盖。协变返回允许某些基类指针或引用改为派生类指针或引用，不能随意把返回的 shared_ptr<Base> 换成 shared_ptr<Derived>。

去掉 using 后，`grid.reset()` 查找遇到 Grid 的同名声明就停下，参数不匹配也不会自动回基类找。那是隐藏。重载发生在可见候选之间，覆盖涉及虚函数和派生关系。显式写 `obj.Base::f()` 会抑制这次虚分派。

## 传值会丢掉哪一半

```cpp
struct Sensor {
    virtual ~Sensor() = default;
    virtual int channels() const { return 1; }
};
struct Stereo : Sensor {
    int channels() const override { return 2; }
};
int by_value(Sensor s) { return s.channels(); }
int by_ref(const Sensor& s) { return s.channels(); }
```

传入 Stereo{}，分别返回 1 和 2。按值构造了独立 Sensor，对象切片发生在调用虚函数以前。异构队列可存 unique_ptr<Sensor>。若还要求复制整个队列，设计虚 clone 返回基类智能指针，逐个复制动态类型。

普通 `delete base_ptr` 删除实际派生对象时，基类应有虚析构，否则在通常的删除方式下行为未定义，不能只说会少调用一个析构。unique_ptr<Base> 默认删除器同样走 delete Base*。若接口禁止经基类删除，可以用 protected 非虚析构。shared_ptr 从实际 Derived* 建立控制块时可保留正确删除操作，但在已转换成 Base* 后才建控制块可能丢失这条信息。

## 构造中为什么调用不到派生实现

基类构造函数执行时派生成员尚未构造。从这个构造函数针对本对象发起虚调用，只会分派到当前构造层级。析构时方向相反。直接或间接在此期间对当前对象虚调用纯虚函数会触发未定义行为。采用工厂在对象完整构造后再 start。

常见 ABI 用对象内的虚表指针找到表项，再做间接调用。多重继承可能有多个相关指针，派生指针转第二基类指针可能调整地址，调用桩还可能修正 this。菱形结构用虚继承共享一个虚基类子对象，由最派生类负责初始化。标准约束可观察行为，没有规定表的位置、数量和槽序。编译器若证明目标唯一还可去虚化。

## 四种转换如何选

- static_cast 表达明确的数值或类型关系。向下转换不做动态检查，必须自己证明实际对象满足条件。
- dynamic_cast 在多态层次做受检查的向下或横向转换。指针失败为空，引用失败抛 std::bad_cast。typeid 对多态泛左值可给出动态类型信息。
- const_cast 调整 cv 限定，不能借它改真正的常量。
- reinterpret_cast 处理低层表示关系，不提供有效对象、对齐或读写许可。

面试追问“插件一定要继承吗”。运行时替换规划器、稳定较小的操作集合适合虚接口。编译期已知的代价函数可用模板便于内联。仅复用日志、配置和缓存优先组合，避免让调用者误以为派生对象能满足基类全部契约。

---

[总导航](../README.md) · [下一章　拆开项目里的模板](09-templates.md)
