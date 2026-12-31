# 怎么查证一条 C++ 结论

[回到导航](README.md)

先确定项目的标准选项、编译器、标准库、目标架构。把问题分成语义要求、特定实现、某次运行观察三层。下面的条款链接指向滚动工作草案，含较新修订。核对历史版本时用 [C++17 N4659](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2017/n4659.pdf)、[C++20 N4861](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2020/n4861.pdf) 和 [C++23 N4950](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2023/n4950.pdf) 交叉查同名条款。草案与付费正式标准的版本须区分。

| 章节 | 定位入口 | 带着什么问题读 |
|---|---|---|
| 01–04 | [引用初始化](https://eel.is/c++draft/dcl.init.ref)、[复制消除](https://eel.is/c++draft/class.copy.elision) | 绑定的是谁，省略是允许还是必需 |
| 05–08 | [对象寿命](https://eel.is/c++draft/basic.life)、[构造析构期](https://eel.is/c++draft/class.cdtor)、[共享所有权构造](https://eel.is/c++draft/util.smartptr.shared.const) | 对象还有效吗，访问指针等不等于删除目标 |
| 08、19 | [Itanium C++ ABI](https://itanium-cxx-abi.github.io/cxx-abi/abi.html) | 查第 2 章的布局和虚表，不能直接推广到 MSVC |
| 09–11 | [调用推导](https://eel.is/c++draft/temp.deduct.call)、[约束排序](https://eel.is/c++draft/temp.constr.order) | 实参先做哪些调整，约束何时更强 |
| 12–15 | [vector 修改](https://eel.is/c++draft/vector.modifiers)、[无序容器](https://eel.is/c++draft/unord.req) | 找失效范围和异常保证的例外 |
| 16–18 | [冲突访问](https://eel.is/c++draft/intro.races)、[原子顺序](https://eel.is/c++draft/atomics.order)、[条件变量](https://eel.is/c++draft/thread.condition.condvar)、[等待表达式](https://eel.is/c++draft/expr.await) | 哪一步真的建立同步，哪个对象必须活到恢复 |
| 19、20 | [CMake 依赖](https://cmake.org/cmake/help/latest/command/target_link_libraries.html)、[AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html)、[ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html) | 找目标传播规则和工具不支持的情况 |
| 21 | [epoll(7)](https://man7.org/linux/man-pages/man7/epoll.7.html)、[recv(2)](https://man7.org/linux/man-pages/man2/recv.2.html)、[send(2)](https://man7.org/linux/man-pages/man2/send.2.html) | 返回值是字节数、EOF 还是错误，哪些条件需要重试 |
| 22 | [ROS 2 Jazzy 回调组](https://github.com/ros2/ros2_documentation/blob/jazzy/source/How-To-Guides/Using-callback-groups.rst)、[执行器](https://github.com/ros2/ros2_documentation/blob/jazzy/source/Concepts/Intermediate/About-Executors.rst)、[Action 设计](https://design.ros2.org/articles/actions.html) | 区分目标确认、取消响应、状态变化与最终结果 |

## 读一段标准措辞的示范

听到“vector 每次扩容必然是两倍”时，先问要证明哪部分。进入 vector.modifiers 查插入操作的复杂度和失效，再看 vector.capacity 中 reserve 对容量的要求。容量至少满足请求、尾插均摊常数，并不会唯一确定增长因子。在目标平台打印每次 capacity 变化可以验证该版本行为，不能把序列写成跨平台断言。

查语言变化时先找条款名，再比较历史草案和相应缺陷修正记录。编译器接受一段代码可能因为扩展、旧规则或尚未实现诊断。用 -std=c++17 与 -std=c++20、-pedantic-errors、至少两套编译器缩小差异。两者若都链接 libstdc++，不构成两种标准库实现的交叉验证。
