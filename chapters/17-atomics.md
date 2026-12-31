# 17　内存模型与发布协议

[总导航](../README.md) · [上一章](16-locks.md)

## 为什么加了一个原子标志仍可能错

两个线程并发地对同一内存位置执行冲突操作（例如一写一读或两次写），至少一次非原子，且彼此没有 happens-before 顺序，就构成数据竞争。对象生命周期的开始和结束也可能与重叠存储上的访问冲突。普通数据竞争导致未定义行为。即使所有字段都改成原子，先检查再更新的业务逻辑仍可能错误。

```cpp
struct Slot {
    int payload = 0;
    std::atomic<bool> ready{false};
};
void publish(Slot& s) {
    s.payload = 42;
    s.ready.store(true, std::memory_order_release);
}
int consume(Slot& s) {
    s.ready.wait(false, std::memory_order_acquire);
    return s.payload;
}
```

**这里故意漏了一步**。C++20 wait 在值仍等于 false 时可以阻塞。生产者要在 store 后调用 `s.ready.notify_all();`，否则已睡眠的读者可能一直没有被唤醒。可见性和唤醒是两件事。[完整修正版](../examples/publish.cpp) 使用一次发布、多读者，发布后不再改 payload。

证明读到 42 要说出三段关系。第一，同线程中写 payload 排在 release 存储之前。第二，读者的 acquire 读到此次发布的 true，建立 synchronizes-with。第三，读 payload 在 acquire 之后。happens-before 传递起来，普通 int 的读写有序。把 release 和 acquire 都改成 relaxed，标志仍是原子的，但对普通 payload 的访问失去了这条同步链。notify 本身也补不回来。

若下一帧马上覆盖 payload，第一次握手无法保护尚未读完的线程。需要回收确认、互斥、每帧不可变快照或明确的缓冲区所有权协议。wait 按值比较，短暂的 false、true、false 变化也可能被错过。

## 内存序怎么选

| 顺序 | 典型用途 | 不能由此推出 |
|---|---|---|
| relaxed | 独立统计量 fetch_add | 看到计数就能读关联普通对象 |
| release 与 acquire | 交接初始化结果 | 随便对另一个原子做 acquire 就能配对 |
| acq_rel | 读改写同时接收旧状态、发布新状态 | 可以给普通 load 使用 release |
| seq_cst | 默认值，额外给相应顺序一致操作建立单一总序 | 多条语句合并成一笔原子事务 |

每个原子对象有自己的修改顺序。volatile 常用于实现定义的硬件访问等情境，不给线程间访问提供互斥或同步。`count = count + 1` 即使 count 是 atomic，也分成读和写，两人都读到 4 后都写 5 就丢一次。用 fetch_add 或原子 ++。

## 手写一个只增不减的峰值记录器

```cpp
void record(std::atomic<int>& peak, int value) {
    int old = peak.load(std::memory_order_relaxed);
    while (old < value &&
           !peak.compare_exchange_weak(old, value,
                                       std::memory_order_relaxed,
                                       std::memory_order_relaxed)) {}
}
```

期望值 old 是输入也是输出。若另一线程把 4 更新为 10，本线程想写 7，CAS 失败会把 old 改为 10，下一轮直接退出。若改成 5，就继续尝试。weak 允许伪失败，循环中合适。strong 避免伪失败，仍可能因值不同失败。失败路径只是读，不能用 release 或 acq_rel。这里没有顺带发布峰值对应的样本，因此 relaxed 足够。

**追问 ABA**　读到链表头地址 A，期间其他线程移除 A、操作 B、又把地址 A 放回。只比较地址的 CAS 可能成功，之前保存的后继却已过期。版本标签能缓解身份混淆，仍可能回绕，也无法单独保证解引用期间的内存回收安全。需要安全回收协议，如危险指针、epoch 或受锁保护的所有权。

atomic 不保证所有类型都用无锁指令，查看 is_lock_free 或 is_always_lock_free。无锁强调系统整体进展，不保证每线程有限步完成，后者要求更强的无等待保证。两个独立热点计数即使无数据竞争，也可能因同一缓存行反复失效而变慢。先测多线程扩展曲线，再尝试按线程累加、批量合并或隔离缓存行。

---

[总导航](../README.md) · [下一章　异步结果与协程](18-async.md)
