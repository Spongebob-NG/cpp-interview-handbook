# 11　从闭包到任务队列

[总导航](../README.md) · [上一章](10-constraints.md)

## 看懂队列里究竟放了什么

```cpp
int limit = 3;
auto check = [limit, hits = 0](int cost) mutable {
    if (cost <= limit) ++hits;
    return hits;
};
auto other = check;
limit = 0;
```

lambda 表达式产生一个闭包对象。可以想象一个匿名类拥有 limit 和 hits 两个数据成员，重载了 `operator()(int)`。捕获在创建闭包时发生。依次调用 `check(2)`、`check(2)`、`other(2)` 得 1、2、1。两份闭包各自持有快照。mutable 允许改按值捕获的副本，外部 limit 仍为 0。

改成 `[&limit, hits = 0]` 则读外部对象，外部变量必须在每次调用时存活，多线程还要考虑同步。`[this]` 保存访问原对象的指针，不保活。成员函数里的 `[=]` 也不会自动把所有成员复制，C++20 起隐式捕获 this 的这种写法被弃用。C++17 的 `[*this]` 拷贝对象，内部裸指针仍可能指向旧资源。无捕获 lambda 可转匹配的普通函数指针，有状态回调要提供存放状态的地方。

## 同一接口能装几种函数

```cpp
struct Motor {
    int rpm = 0;
    void set(int v) { rpm = v; }
};
Motor m;
auto setter = &Motor::set;
std::invoke(setter, m, 120);
int& slot = std::invoke(&Motor::rpm, m);
auto bound = std::bind(setter, std::ref(m), std::placeholders::_1);
bound(240);
```

成员函数指针还缺一个对象。invoke 统一了普通调用、成员函数和成员数据访问，slot 引用 m.rpm，最后读到 240。bind 默认对绑定参数做衰变后存储，少写 ref 会操作内部副本。`[&m](int v){m.set(v);}` 在这里直接展示借用关系。两者都不能让 m 自动延寿。

| 接口 | 适合场景 | 代价与限制 |
|---|---|---|
| 函数指针 | 无状态策略、特定 C 回调 | 状态常另传上下文指针，注意调用约定与寿命 |
| 模板参数 F | 同步算法、可内联热路径 | 不同类型会产生不同实例，定义通常要可见 |
| std::function<void()> | 异构任务放进同一容器 | 擦除具体类型，需要可复制目标，调用可能间接跳转或分配 |
| C++23 std::move_only_function<void()> | 携带独占资源的任务 | 封装本身不能复制，调用前要保证非空 |

类型擦除常见实现保存目标对象和调用、复制、销毁等操作入口。小对象可能内嵌，不能假设固定缓冲大小或所有 lambda 都零分配。空 std::function 调用抛 bad_function_call，空 move_only_function 调用违反前提。

## 一个让 std::function 报错的合法闭包

```cpp
auto data = std::make_unique<int>(42);
auto task = [p = std::move(data)] { return *p; };
std::packaged_task<int()> job(std::move(task));
auto result = job.get_future();
job();
assert(result.get() == 42);
```

初始化捕获将独占指针转交给闭包，闭包因此不能拷贝。std::function 就算接收右值也要求目标可复制。若用 C++17，可让只移动的 packaged_task 承接，代价是维护结果共享状态。这里 job() 在当前线程执行，不会自动创建新线程。不要为了满足容器的复制要求就把所有权无条件改成 shared_ptr。

**异步审查**　回调注册在 A，存储在 B，执行在 C。逐一写下 B 何时释放闭包，C 是否可能在注销后执行，捕获的对象由谁保活，最后一次引用会在哪个线程释放。即使外部已注销，已排队的副本也可能还在。弱引用解决寿命，代次检查解决旧请求，互斥解决并发修改，三者分别需要证据。

---

[总导航](../README.md) · [下一章　顺序容器与字符串](12-sequence.md)
