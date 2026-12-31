# C++ 面试知识体系与高频八股文学习手册

从一行声明读到一个能取消任务的调度器。正文从 C++17 起步，综合实验使用 C++20，额外特性单独标明。

**第一次读**　从 01 开始，遮住代码下方的解释，写出对象是谁、何时销毁、调用哪个函数。改动一处条件，再预测结果。

- 看不懂项目签名，按 02、04、09、10、11 阅读。
- 遇到退出崩溃，先查 05、07、11、16，再用 20 的方法收集证据。
- 面试问容器选型，连读 12 至 14，再看 22 如何处理取消和旧任务。
- 准备 Linux 与机器人岗位，读完 16 至 22 后合上资料做 23 的模拟面试。

## 一　声明与调用

- [01 读懂一条声明](chapters/01-types.md) · 声明与定义、作用域、内置类型、初始化、转换、行为分类
- [02 指针、引用和借用](chapters/02-borrow.md) · 数组退化、函数指针、const、传参、临时量、视图、悬垂
- [03 函数调用到底选谁](chapters/03-functions.md) · 默认参数、重载、转换序列、名字查找、ADL、运算符
- [04 推导和移动](chapters/04-values.md) · 值类别、auto、decltype、引用折叠、完美转发、返回值优化

## 二　对象、资源与多态

- [05 类如何维持不变量](chapters/05-objects.md) · 访问、this、构造顺序、拷贝与移动、特殊成员、RAII、异常安全
- [06 从一块内存到一个对象](chapters/06-storage.md) · 存储期、生命周期、对齐、别名、new/delete、定位构造、分配器
- [07 给每份资源指定负责人](chapters/07-ownership.md) · unique_ptr、删除器、控制块、别名构造、weak_ptr、循环引用
- [08 多态与布局](chapters/08-dispatch.md) · 继承、覆盖与隐藏、切片、虚析构、纯虚、RTTI、多继承与ABI

## 三　泛型与回调

- [09 拆开项目里的模板](chapters/09-templates.md) · 实例化、特化、依赖名、推导、变参、折叠、CTAD
- [10 编译期选择](chapters/10-constraints.md) · SFINAE、类型萃取、void_t、if constexpr、Concepts、constexpr、CRTP
- [11 从闭包到任务队列](chapters/11-callbacks.md) · 捕获、mutable、invoke、bind、类型擦除、只移动任务、回调寿命

## 四　标准库与错误

- [12 顺序容器与字符串](chapters/12-sequence.md) · vector扩容、失效、异常保证、deque、list、array、string、适配器
- [13 按键查找与优先级](chapters/13-indexes.md) · map、哈希、rehash、比较器、堆、惰性删除、复杂度
- [14 迭代器和算法](chapters/14-algorithms.md) · 区间、二分、排序、erase-remove、投影、惰性视图
- [15 失败路径也是接口](chapters/15-errors.md) · 异常传播、noexcept、错误码、optional、variant、any、expected、解析

## 五　并发与异步

- [16 线程与条件变量](chapters/16-locks.md) · 传参、join、jthread、停止令牌、死锁、谓词、队列关闭
- [17 内存模型与发布协议](chapters/17-atomics.md) · 数据竞争、happens-before、内存序、CAS、ABA、无锁、伪共享
- [18 异步结果与协程](chapters/18-async.md) · future、promise、async、packaged_task、线程池、协程帧与取消

## 六　工程、项目与面试

- [19 从头文件到可执行文件](chapters/19-build.md) · 翻译单元、ODR、inline、链接、动态库、ABI、PImpl、CMake、模块
- [20 定位错误与性能瓶颈](chapters/20-diagnose.md) · 告警、GDB、Sanitizer、测试、基准、缓存、分配、延迟分位数
- [21 Linux服务的资源边界](chapters/21-linux.md) · fd、TCP分帧、部分读写、epoll、背压、进程与线程、退出
- [22 机器人调度器走读](chapters/22-robot.md) · 状态机、所有权、优先级、取消、超时、过期回调、ROS2映射
- [23 模拟面试与手写题](chapters/23-interview.md) · 口述推演、反例、追问、现场实现、测试设计、项目表达与自评

[编写清单与恢复记录](PROGRESS.md)
