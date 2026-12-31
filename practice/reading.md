# 从真实风格的接口读懂现代 C++ 项目

[总导航](../README.md)

## 第一次打开仓库，顺着一次调用读

先看 CMake 中的可执行目标，找 main，定位它构造了谁、把回调注册给谁。接着看公开头文件，圈出类型别名、所有权和错误通道。最后沿任务执行、取消和析构三条路径读实现。模板报错时把类型代入一遍。宏、编译开关和平台替换实现要以实际编译命令为准。

[本节实验](../examples/reading.cpp) 模拟任务消息入口。读到下面的声明时，先把它翻译成中文。

```cpp
using Event = std::variant<Start, Cancel>;
using Catalog = std::unordered_map<int, std::string>;
[[nodiscard]] bool apply(Catalog& jobs, const Event& event);
```

using 给现有类型起别名，不产生新类型。若要避免把 JobId 和 RobotId 传反，两个都 using 为 int 没用，可分别用 struct 包装并显式构造。Event 在一个对象里保存 Start 或 Cancel。Catalog& 表示原地更新；事件只读借入。nodiscard 鼓励在忽略结果时诊断，依然要自己规定 false 表示什么。实验约定插入重复键和取消未知键都返回 false。

## 那个只有三行的访问器到底定义了什么

```cpp
template<class... F>
struct Match : F... { using F::operator()...; };
template<class... F> Match(F...) -> Match<F...>;
```

把两个 lambda 分别叫 A 和 B。展开后 Match<A,B> 公开继承 A、B，并用两条 using 把两种调用运算符带进同一重载集合。末行是 C++17 推导指引，构造 `Match{lambda1,lambda2}` 时能推出模板实参。std::visit 检查每种可能的调用，运行时根据当前分支选目标。此处两个分支都返回 bool。若增加 Pause 而没有增加对应操作，编译失败往往比运行时遗漏消息容易发现。

```cpp
auto [it, inserted] = jobs.try_emplace(start.id, start.name);
```

结构化绑定把返回的 pair 拆成迭代器和插入结果。auto 接住的是 pair，迭代器仍指向真实容器。改成遍历 `for (auto [id,name] : jobs)` 会复制每个键值对，改 name 不会改表。用 `auto& [id,name]` 才能修改映射值，键依然是 const。C++17 的 `if (auto it = jobs.find(id); it != jobs.end())` 把 it 可见范围收在 if 和 else 内。

## 从一组参数转到调用

```cpp
template<class Fn, class... Args>
decltype(auto) call(Fn&& fn, Args&&... args)
    noexcept(std::is_nothrow_invocable_v<Fn, Args...>) {
    return std::invoke(std::forward<Fn>(fn),
                       std::forward<Args>(args)...);
}
```

fn 也需要转发，因为函数对象可以按 & 和 && 重载 operator()。条件 noexcept 根据实际调用是否可能抛出决定外层函数的异常说明。decltype(auto) 让成员数据访问的引用结果留下来。实验中 `auto& id = call(&Start::id, request);` 会修改 request。若传临时 Start 再把成员引用存起来，函数不会帮你延长寿命。

std::tuple 保存异构值。std::apply 将 tuple 中的元素按次序作为参数传到函数，概念上类似 `invoke(f, get<0>(t), get<1>(t))`。`std::tie(a,b)` 打包已有左值的引用。forward_as_tuple 可以保存右值引用，不适合长期持有临时量。

## 代码审查中的版本问题

| 标准 | 在项目里最值得识别的变化 | 可问自己的反例 |
|---|---|---|
| C++11 | auto、右值引用、lambda、范围 for、智能指针、线程、原子、constexpr | 具名右值引用传下去为什么成左值 |
| C++14 | 泛型 lambda、初始化捕获、make_unique、函数返回类型推导 | 捕获 unique_ptr 后为什么不能复制 |
| C++17 | 结构化绑定、CTAD、折叠、if constexpr、inline 变量、optional、variant、string_view、filesystem | view 为什么比源对象更容易悬垂 |
| C++20 | Concepts、ranges、span、协程、jthread、三路比较、指定初始化、模块 | 默认比较的字段顺序就是业务优先级吗 |
| C++23 | expected、move_only_function、显式对象形参、部分范围算法增强 | 切换语言开关后标准库一定提供实现吗 |

C++20 的 `struct Key { int zone, id; auto operator<=>(const Key&) const = default; };` 按成员顺序比较，可同时得到相应的相等比较。成员含浮点时需考虑 NaN 的无序结果。C++20 指定初始化如 `Key{.zone=3,.id=5}` 要遵从声明顺序，不能套用 C 的所有写法。C++23 的显式对象形参可把对象写进参数列表，方便共享不同 cv/ref 限定实现，但要检查工具链支持。用 <version> 中相应特性测试宏区分语言支持和库支持。

## 从设计模式回到具体需求

- 算法有多个运行时版本，可用策略接口控制替换。只有一个 cost 操作时，函数对象比建立整套继承树更轻。
- 工厂负责“从配置选出具体实现”，构造完成再注册回调。失败时通过返回值或异常反馈，避免把半成品发布出去。
- 观察者适合一条消息通知多个订阅方。约定注销后的在途回调、异常隔离和所有权，避免在持订阅表锁时调用用户代码。
- 适配器把第三方导航结果翻译为内部事件，业务调度器不用理解 ROS 消息布局。依赖注入可让测试替换时钟、执行器与存储。
- 若面试要求线程安全单例，可让 instance 返回函数局部 static 对象的引用，限制构造并删除复制。C++11 保障并发首次初始化，构造抛异常后下次可重试，递归进入同一初始化有问题。对象自己的操作还要同步。全局隐藏依赖会让多实例测试和退出顺序更难控制。

最后做一个改动：给 Start 加一个只能移动的载荷。此时 const Event& 不能交出所有权。选择是让处理函数按值接收并移动载荷，或把不可变数据放到共享快照中。先写出提交失败后谁还能重试，再决定签名。
