# 编写进度与恢复入口

目标 Spongebob-NG/cpp-interview-handbook，分支 main。勾选表示该单元正文已写入，整体验收另记。

## 当前断点

本版编写和验收完成。23 章、3 个专项、24 道反例题、45 分钟模拟面试和 13 个独立 C++ 实验已入库。没有待补的主线章节。最近一次校读覆盖全部 46 个文件，逐文件回读与提交稿一致。版本以 main 的 Git 历史为准。

## 验收记录

- [验证运行 52979031504](https://github.com/Spongebob-NG/cpp-interview-handbook/actions/runs/52979031504) 对应代码提交 9a811a0。后续仅改文档。Ubuntu 24.04 运行环境，GCC 13.3.0 和 Clang 18.1.3 各通过 13/13 个 CTest 用例。
- 两个编译器分别追加运行 queue、publish、async、pool，每个用例各 20 次，均通过。Clang 的 ASan 与 UBSan 组合构建也通过 13/13。这些结果不能证明所有线程交错和全部输入都安全。
- 已检查 Markdown 相对链接目标、围栏配对、目录与实验目标对应关系。全文只用普通 Markdown、表格和代码。章节中的教学片段包含故意错误、部分声明和伪业务上下文，自动构建范围是 examples 下的 13 个完整程序。
- 未运行 TSan、Windows/MSVC、真实网络负载、ROS 2 中间件或机器人实机测试。调度实验使用单事件循环模型和模拟时钟，分帧实验使用内存输入。未给出未经实测的性能结论。
- 下次收到新要求时先按下方恢复步骤核对版本。改源码后运行 README 的 CMake 和 CTest 命令，核对工作流。改文档后检查所有相对路径和断点。若扩展机器人专题，可先为调度器增加慢速参考模型差分测试，另行验证目标接受前取消和失联恢复。

## 恢复步骤

1. 先读本文件、[README](README.md)、git status、git log -8 --oneline 和 git diff。仅有 GitHub 连接时读取 main 提交和递归树。
2. 阅读末章、下一章已有草稿、实验和测试。文件领先于清单时先验收再补记，保留他人修改。
3. 每节写完即保存，每章同步目录、断点和实验，按专题提交并核对远端 SHA。推送失败保留工作树与提交，禁止强推。
4. 验收须能解释语法、推演执行、指出失败边界并回答追问。区分语言规则与平台观察。记录测试版本和未验证平台，检查相对链接。

## 知识清单

- [x] [01 读懂一条声明](chapters/01-types.md)。声明与定义、作用域、内置类型、初始化、转换、行为分类。
- [x] [02 指针、引用和借用](chapters/02-borrow.md)。数组退化、函数指针、const、传参、临时量、视图、悬垂。
- [x] [03 函数调用到底选谁](chapters/03-functions.md)。默认参数、重载、转换序列、名字查找、ADL、运算符。
- [x] [04 推导和移动](chapters/04-values.md)。值类别、auto、decltype、引用折叠、完美转发、返回值优化。
- [x] [05 类如何维持不变量](chapters/05-objects.md)。访问、this、构造顺序、拷贝与移动、特殊成员、RAII、异常安全。
- [x] [06 从一块内存到一个对象](chapters/06-storage.md)。存储期、生命周期、对齐、别名、new/delete、定位构造、分配器。
- [x] [07 给每份资源指定负责人](chapters/07-ownership.md)。unique_ptr、删除器、控制块、别名构造、weak_ptr、循环引用。
- [x] [08 多态与布局](chapters/08-dispatch.md)。继承、覆盖与隐藏、切片、虚析构、纯虚、RTTI、多继承与ABI。
- [x] [09 拆开项目里的模板](chapters/09-templates.md)。实例化、特化、依赖名、推导、变参、折叠、CTAD。
- [x] [10 编译期选择](chapters/10-constraints.md)。SFINAE、类型萃取、void_t、if constexpr、Concepts、constexpr、CRTP。
- [x] [11 从闭包到任务队列](chapters/11-callbacks.md)。捕获、mutable、invoke、bind、类型擦除、只移动任务、回调寿命。
- [x] [12 顺序容器与字符串](chapters/12-sequence.md)。vector扩容、失效、异常保证、deque、list、array、string、适配器。
- [x] [13 按键查找与优先级](chapters/13-indexes.md)。map、哈希、rehash、比较器、堆、惰性删除、复杂度。
- [x] [14 迭代器和算法](chapters/14-algorithms.md)。区间、二分、排序、erase-remove、投影、惰性视图。
- [x] [15 失败路径也是接口](chapters/15-errors.md)。异常传播、noexcept、错误码、optional、variant、any、expected、解析。
- [x] [16 线程与条件变量](chapters/16-locks.md)。传参、join、jthread、停止令牌、死锁、谓词、队列关闭。
- [x] [17 内存模型与发布协议](chapters/17-atomics.md)。数据竞争、happens-before、内存序、CAS、ABA、无锁、伪共享。
- [x] [18 异步结果与协程](chapters/18-async.md)。future、promise、async、packaged_task、线程池、协程帧与取消。
- [x] [19 从头文件到可执行文件](chapters/19-build.md)。翻译单元、ODR、inline、链接、动态库、ABI、PImpl、CMake、模块。
- [x] [20 定位错误与性能瓶颈](chapters/20-diagnose.md)。告警、GDB、Sanitizer、测试、基准、缓存、分配、延迟分位数。
- [x] [21 Linux服务的资源边界](chapters/21-linux.md)。fd、TCP分帧、部分读写、epoll、背压、进程与线程、退出。
- [x] [22 机器人调度器走读](chapters/22-robot.md)。状态机、所有权、优先级、取消、超时、过期回调、ROS2映射。
- [x] [23 模拟面试与手写题](chapters/23-interview.md)。口述推演、反例、追问、现场实现、测试设计、项目表达与自评。
- [x] [手写值类型、独占指针与异常回滚](practice/resource.md)
- [x] [把条件变量、模板和 future 组装成有界线程池](practice/pool.md)
- [x] [从真实风格的接口读懂现代 C++ 项目](practice/reading.md)
- [x] [24 道反例训练](REVIEW.md) 和四周实作路线。
