# 18　异步结果与协程

[总导航](../README.md) · [上一章](17-atomics.md)

## 拿到结果和安排执行是两件事

```cpp
std::packaged_task<int(int)> calc([](int x) {
    if (x < 0) throw std::invalid_argument("cost");
    return x + 1;
});
auto f = calc.get_future();
std::jthread worker(std::move(calc), 6);
int answer = f.get();
```

packaged_task 把一次函数调用与共享状态连接起来。先取 future，再把任务移动给线程。worker 调用任务，将 7 存入共享状态。get 等待就绪后取值，若传 -1，get 会在当前线程重抛保存的异常。拿到结果不等于管理好了线程寿命，这里 jthread 在离开作用域时负责 join。

- promise 适合手动填结果或异常，例如网络回调匹配请求后 set_value。若提供者没写结果就销毁，等待方可能收到 broken_promise。重复设置也会报错。超时和正常回调必须竞争同一个完成权。
- future 通常独占取值。wait 只等就绪，get 消费结果，之后不能继续 get。需要多个观察者用 share 得到 shared_future，每个线程持有自己的副本，被返回的引用仍有寿命约束。
- async 默认允许异步或延迟执行。deferred 任务通常等到首次非定时等待才在等待线程执行。wait_for 还可能返回 deferred。强制 launch::async 要考虑线程资源耗尽。丢弃一个持有异步共享状态最后引用的临时 future 可能在语句末等待，让本想并发的两次调用串行。
- wait_for 超时仅说明这次没等到，没有取消任务。若把局部 promise 的引用交给回调，调用者超时返回后就埋下悬垂。应由请求上下文共同管理状态和截止时间。

## 线程池为什么也会死锁

固定两个工作线程，任务 A、B 各向同一池提交子任务后 get。两条线程都在等，队列中的子任务无人执行。此时可能没有一把互斥锁被长期持有。可把依赖改成完成后投递下一步、按资源隔离线程池或让等待线程参与执行。简单增加线程只会推迟饱和。

线程池的 submit 至少要规定满载如何反馈、关闭时丢弃还是排空、被拒绝的任务对应怎样的结果。第 16 章的 int 可以换成只移动的可调用对象。先锁内取出，再锁外执行，顶层捕获未处理异常。单个长任务不能靠把队列清空来取消。

## 一个可以亲手 resume 的 C++20 协程

打开 [暂停实验](../examples/async.cpp)，从 main 往上读。

```cpp
Step twice(int& n) {
    ++n;
    co_await std::suspend_always{};
    ++n;
}
```

1. 在这个例子里，调用 twice 构造协程状态，promise_type 的 get_return_object 交出帧句柄。initial_suspend 返回 suspend_always，调用者立即拿到 Step，此时 n 仍为 0。这里的 promise_type 是协程协议的一部分，与 std::promise 是不同机制。
2. 第一次 resume 执行第一条 ++n。对普通等待器，await_ready 若为假，会在挂起后调用 await_suspend，决定何时由谁恢复。这里直接把控制权交还调用者，n 为 1。
3. 第二次 resume 从 await_resume 继续，n 变 2。函数走到末尾，return_void 和 final_suspend 让帧停在最终挂起点。done 为真，此后不能再 resume。
4. Step 独占句柄，在析构中 destroy 已挂起的帧。禁止复制避免两次销毁。引用参数 n 仍然只是引用，帧不会为它延寿。实验中 n 比 Step 先声明，销毁时顺序相反。

协程可以在同一线程挂起、恢复，不会自动把阻塞系统调用变成异步 I/O。真实网络等待器需要注册事件，完成时恢复，取消时阻止过期通知访问已销毁的帧。不要让普通 mutex 跨越可能换线程的挂起点。示例在未处理异常时直接终止，业务版本应在 promise 保存 exception_ptr 并在结果边界重抛。

---

[总导航](../README.md) · [下一章　从头文件到可执行文件](19-build.md)
