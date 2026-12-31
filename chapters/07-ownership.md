# 07　给每份资源指定负责人

[总导航](../README.md) · [上一章](06-storage.md)

## 给一帧地图数据画清责任

先问“最后谁负责释放”。只有 Planner 持有地图，就让它按值存放或用 unique_ptr。只读取地图的算法接收 `const Map&`。异步任务确实要跨越 Planner 的寿命再读地图，才让任务持有 `shared_ptr<const Map>`。观察者可以缺席时用 weak_ptr。

```cpp
using File = std::unique_ptr<std::FILE, decltype(&std::fclose)>;
File file{std::fopen("trace.log", "a"), &std::fclose};
if (!file) throw std::runtime_error("open failed");
auto raw = file.get();
File out = std::move(file);
```

第二个模板参数是删除器的类型，构造时还要给它实际函数指针。get 借出地址，不能 fclose(raw)。移动之后 file 为空，out 接管，raw 的有效性取决于文件是否仍打开。`release()` 放弃管理并交出裸指针，接手者必须负责关闭。`reset()` 则处置旧资源。别写 `p.reset(p.get())`。普通对象优先 make_unique，删除器为空类型时实现常能压缩到一个指针大小，有状态删除器未必如此。

## shared_ptr 为什么同时需要两种信息

```cpp
struct Frame { int seq; std::string payload; };
auto frame = std::make_shared<Frame>(Frame{7, "map"});
std::shared_ptr<int> id(frame, &frame->seq);
std::weak_ptr<Frame> observer = frame;
frame.reset();
assert(*id == 7);
id.reset();
assert(observer.expired());
```

- id 访问 int，却与 frame 共享整个 Frame 的所有权。这叫别名构造。常见实现保存访问指针和控制块指针，控制块管理强、弱计数及销毁信息。不要死背计数初值，不同库表达内部弱引用的方式可能不同。
- 第一次 reset 后 id 仍持有强引用。第二次使最后一个强引用消失，Frame 被销毁。弱引用仍在，控制块还需支持 expired 和 lock。
- make_shared 常把对象和控制块放在一次分配里。大对象若有长期弱观察者，其对象的析构已经发生，但合并的存储可能更晚归还。对象内 string 单独申请的缓冲区会随其析构释放。
- 别名指针指向 vector 内元素时，持有外层 vector 也阻止不了扩容。保证拥有者活着只是第一步。

**事故复盘**　`std::shared_ptr<T> b(a.get());` 从裸地址重新建立独立控制块，两组指针都以为自己负责销毁。应直接复制 a。对象内部需要拿自己的共享所有权时，公开继承 `std::enable_shared_from_this<T>`，由 shared_ptr 正确接管后调用 shared_from_this。构造函数执行期间关联一般尚未建立，C++17 起这种情况下调用会抛 bad_weak_ptr。先工厂创建，再注册。

## 一个永远停不下来的订阅

```cpp
struct Node : std::enable_shared_from_this<Node> {
    std::function<void()> tick;
    int count = 0;
    void start() {
        tick = [w = weak_from_this()] {
            if (auto self = w.lock()) ++self->count;
        };
    }
};
```

若闭包改为捕获 `self = shared_from_this()`，Node 持有 tick，tick 又持有 Node，外部 reset 后强计数仍降不到零。上例用 C++17 的 weak_from_this。lock 一次性尝试取得强所有权，成功后局部 self 保护整个调用。先 expired 再单独 lock 并无额外保证。

**线程安全问到哪一层？** 不同 shared_ptr 实例可并发操作同一所有权组。并发读写同一个指针变量需要同步，例如 C++20 的 atomic<shared_ptr<T>>。对 Node::count 的并发自增仍需互斥或原子。use_count 只是瞬间观察，不能拿它证明独占。最后一次释放可能在任意持有者线程发生，耗时析构要避开控制回路。

[实验](../examples/owners.cpp) 把回调复制到外部，分别在 Node 销毁前后执行。预测第二次为何没有访问已释放对象。

---

[总导航](../README.md) · [下一章　多态与布局](08-dispatch.md)
