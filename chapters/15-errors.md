# 15　失败路径也是接口

[总导航](../README.md) · [上一章](14-algorithms.md)

## “没有任务”和“协议坏了”应该返回同一个值吗

查询当前任务，没有结果很正常，用 `std::optional<Job>`。解析任务 ID 时，空输入、非法字符、溢出可能需要不同反馈。C++23 可以用 `std::expected<int, ParseError>`，成功存 int，失败存调用方能检查的错误。若只需要判断合法，下面这版 C++17 更小。

```cpp
std::optional<int> parse_id(std::string_view s) {
    if (s.empty()) return std::nullopt;
    int id{};
    auto last = s.data() + s.size();
    auto [ptr, ec] = std::from_chars(s.data(), last, id);
    if (ec != std::errc{} || ptr != last || id < 0)
        return std::nullopt;
    return id;
}
```

from_chars 使用半开区间，不要求零结尾。结构化绑定拿到扫描停止位置和错误码。输入 "42x" 时前两位能解析，ec 成功但 ptr 没到末尾。整数重载不会跳过开头空格，也不接受前置加号。这里按数值拒绝负数，因此 "-0" 会得到 0。如果协议规定只能出现十进制数字字符，另加词法检查。`if (auto v = parse_id("0"))` 进入分支，因为判断的是有值，即使 *v 为 0。

optional::value 在空时抛 bad_optional_access。C++17/20 下直接解引用空 optional 违反前提。value_or 的默认值表达式在函数调用前就求值，昂贵回退逻辑要显式分支。expected 的 error 也要在失败路径读取。

## 三个容易混淆的盒子

- optional<T> 表达一个 T 或空。注意 `optional<bool>{false}` 在 if 条件里为真。
- variant<Start,Cancel,Done> 表达封闭的一组消息，std::visit 按当前类型分派。增加消息类型后没有对应重载可在编译时暴露。换类型时若构造抛异常，某些操作可能留下 valueless_by_exception 状态。
- any 存储开放集合中的一个可复制类型，any_cast 依赖具体类型匹配，不会自动把 int 提升为 double。指针形式失败返回空。只为省去设计消息结构使用 any，会把类型错误推迟到运行期。

## 异常如何越过三层函数

假设 worker 调 handle，handle 拿 mutex 的 lock_guard 后调 load，load 打开文件后抛异常。若 worker 外围有匹配处理器，展开会先销毁 load 中已构造的文件对象，再销毁 handle 的守卫解锁，然后进入 catch。抛对象，按 const 引用捕获，派生类处理写在基类之前。`throw;` 重抛当前异常，`throw e;` 可能按 e 的静态类型重新构造并切片。

异常逃出 noexcept 函数会 terminate。栈展开期间析构又让第二个异常逸出也会 terminate。不能指望进程终止路径总能完整展开。线程入口要自己捕获异常，另一个线程里的 try 包住 thread 构造并不能接住工作线程抛出的异常。可用 exception_ptr 或 future 传递。

## 把异常安全写成可检查的后置条件

| 级别 | 以重载配置为例 |
|---|---|
| 基本保证 | 失败后所有资源有归属，配置对象仍满足不变量，值可以变化 |
| 强保证 | 失败后调用者看到的配置不变 |
| 不抛保证 | 操作保证不抛出异常，仍可能通过状态码报告失败 |

```cpp
void reload(Config& live, std::string_view input) {
    Config candidate = parse(input);
    validate(candidate);
    static_assert(std::is_nothrow_swappable_v<Config>);
    using std::swap;
    swap(live, candidate);
}
```

解析和校验都只碰临时对象，最后一步才提交，返回时回收旧配置。这里假设独占访问，且前两步不改共享外部状态。若 parse 已经写库或发车，交换对象不能回滚外部副作用。多线程版本可以先在锁外构造快照，锁内短暂交换，锁外释放旧快照。

**口述练习**　出现 5% 的非法报文要不要每次 throw？先说这是预期输入失败，推荐显式解析结果并统计错误。局部无法恢复、需要跨很多层报告的初始化失败适合异常。跨 C ABI、实时回调或禁止异常的工程要在边界转成约定的结果并保留上下文。

---

[总导航](../README.md) · [下一章　线程与条件变量](16-locks.md)
