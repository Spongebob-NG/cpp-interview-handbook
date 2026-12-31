# 20　定位错误与性能瓶颈

[总导航](../README.md) · [上一章](19-build.md)

## 症状一：退出时偶发崩溃

先让错误可重复。保存输入、编译命令、版本和触发顺序。比如在取任务之后暂停工作线程，关闭 Node，再放行回调。用测试屏障安排顺序，比随意插 sleep 更容易复现。

```bash
cmake -S . -B dbg -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build dbg --parallel 2
ctest --test-dir dbg --output-on-failure
gdb --args dbg/queue
```

进 GDB 后试 `break Queue::close`、`run`、`info threads`、`thread apply all bt`。切到关心的线程和 frame，`print closed`、`print jobs.size()`，用 next 越过函数或 step 进入。优化后变量可能不可见，调试器也可能无法调用内联成员。对某个可疑内存写入可 watch 一个稳定地址。已有 core 时用匹配版本的可执行文件和调试符号。栈顶若是 free，要倒查第一次释放和最后一次合法访问。

### 工具找什么

```bash
cmake -S . -B asan -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build asan --parallel 2
ctest --test-dir asan --output-on-failure
cmake -S . -B tsan -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=thread"
cmake --build tsan --parallel 2
ctest --test-dir tsan -R 'queue|publish|async' --output-on-failure
```

假设 Linux 上安装了匹配运行库。ASan 常抓越界和释放后访问，先读出错读写、释放、分配三处调用栈。UBSan 可抓部分有符号溢出、错位访问等。TSan 跟踪执行到的并发冲突，另建目录运行，不能与 ASan 合在同一次构建。未触发路径没有证据，逻辑上的丢单也可能没有数据竞争。编译期先看 Wall、Wextra、Wpedantic，再按模块试 Wconversion、Wshadow，别用一堆强转消音。

## 症状二：服务没有崩，但偶发慢 200 毫秒

在提交、真正开始执行、完成、回调送达四处记录同一请求的 steady_clock 时间。总时长分别拆成排队、执行和完成传递。若执行只用 3 ms，排队却有 190 ms，优化几何计算不会解决主因。检查队列深度、就绪线程、锁等待、阻塞 I/O 和 CPU 配额。

```bash
cmake -S . -B perf-build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build perf-build
perf stat -r 5 -e cycles,instructions,cache-misses,context-switches ./perf-build/queue
perf record -g -- ./perf-build/queue
perf report
```

perf 依赖系统权限和硬件支持。这只是演示命令，短测试主要测到启动成本。严肃基准要用固定工作量、相同输入分布和预热，多轮记录硬件及编译选项，消费结果防止被优化，分开计入或排除构造成本。采样热点偏向正在 CPU 上运行的代码，等待 I/O 的问题还要看阻塞栈和系统调用。

## 一组能在白板上算完的数据

100 次请求中 98 次耗时 2 ms，1 次 50 ms，1 次 300 ms。平均 5.46 ms。按最近秩定义，排好序后取第 ceil(p×N) 个，P95 为 2，P99 为 50，最大值 300。不同工具有不同插值定义。小样本里单个离群点就能改写尾部判断。压力发生器若等前一个完成才发下一个，还可能系统性漏掉拥塞期间本应到达的请求。

### 如何验证“链表删得快”

比较两种真实工作量。第一种事先持有迭代器做单点删除，第二种先按 ID 线性查找再删。分别控制元素大小、删除比例和分配器。vector 移动连续小对象可能受益于缓存和批量复制，list 访问分散却无需搬后缀。再加一个 ID 索引版本，测总时间和内存。算法复杂度只解释部分成本。

**项目面试表达**　交代原始负载、测量位置、分位数定义、对照组、改变的唯一因素和副作用。没有测过就给出实验设计。测试通过证明的是这些输入下行为符合预期，不能把实验室结果说成机器人平台上的实时保证。

---

[总导航](../README.md) · [下一章　Linux服务的资源边界](21-linux.md)
