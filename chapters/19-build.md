# 19　从头文件到可执行文件

[总导航](../README.md) · [上一章](18-async.md)

## 从一个 undefined reference 反查项目

在仓库根目录执行下面的命令，观察四种产物。以下为 Linux 上 GCC 驱动的常见操作，编译器不必真的启动四个独立进程。

```bash
g++ -std=c++17 -E examples/values.cpp -o values.ii
g++ -std=c++17 -S examples/values.cpp -o values.s
g++ -std=c++17 -c examples/values.cpp -o values.o
nm -C values.o
g++ values.o -o values
./values
```

预处理展开宏和 include，形成翻译单元。编译阶段做解析、类型检查、模板实例化和代码生成。汇编产生带符号与重定位信息的目标文件。链接将对外部名字的引用与定义配对，进行重定位。动态依赖还需要装载器参与。nm 中 U 表示当前文件仍需别处提供，并不单独说明链接一定失败。

## 让同一条声明经历三种失败

```cpp
// cost.hpp
#pragma once
int cost(int distance);

// cost.cpp
#include "cost.hpp"
int cost(long distance) { return distance > 0 ? 1 : 0; }

// main.cpp
#include "cost.hpp"
int main() { return cost(3); }
```

1. 删掉 main.cpp 的 include，调用点找不到声明，编译失败。
2. 保留声明并分别编译两个文件，调用点需要 cost(int)，定义却是合法的另一重载 cost(long)。用 `nm -C main.o cost.o` 对照符号。修正签名后还必须把 cost.o 加进链接目标。
3. 把普通非 inline 的 cost 定义放进头文件，两个翻译单元都包含它，通常链接器报告重复定义。include guard 或广泛支持的 pragma once 只能防同一翻译单元的重复包含。

ODR 要求遵守单一定义规则。inline 函数和 C++17 inline 变量等可满足条件地跨翻译单元多处定义，通常需相同记号序列且相关查找结果一致。用宏让不同文件看到不同类布局可能违反 ODR，工具不一定诊断。inline 不要求机器码内联。优化器也可以内联没写 inline 的函数。

### 同一个 static 有几种意思

命名空间的 static 函数或变量为内部链接，头文件中的这种变量通常每个翻译单元各一份。匿名命名空间也常用来隐藏实现。函数内 static 保留跨调用状态。类的 static 成员由对象共享，静态成员函数没有 this。不要在头文件中用全局 using namespace std，名字会进入包含者的查找环境。

## 现代 CMake 要看依赖如何传播

本仓库的 [CMakeLists.txt](../CMakeLists.txt) 将每个实验变成独立 target。`add_lab(values 17)` 将 values 和 17 作为函数参数，add_executable 指定源文件，CXX_STANDARD_REQUIRED 禁止降级，add_test 把可执行目标登记到 CTest。Threads::Threads 让平台自行决定线程所需的编译链接选项。

```cmake
add_library(planning STATIC src/planner.cpp)
target_include_directories(planning PUBLIC include)
target_compile_features(planning PUBLIC cxx_std_20)
target_link_libraries(planning PRIVATE Threads::Threads)
add_executable(dispatch src/main.cpp)
target_link_libraries(dispatch PRIVATE planning)
```

这是另一个项目的示意片段。PUBLIC 的使用要求既给本目标也给消费者。PRIVATE 给本目标，INTERFACE 只给消费者。静态库不会把所有私有依赖的机器码自动打包进去，最终链接仍可能需要传递相应的链接项。排查时先看 `cmake --build build --verbose` 中的实际命令，再看 compile_commands.json。Make 或 Ninja 根据生成的依赖图执行增量构建。

## 动态库与源码兼容是两道问题

Linux 静态库常是 .o 的归档，传统 GNU 链接按顺序按需抽取，依赖者常放在提供者之前。共享库可被多个进程映射，依赖符号、搜索路径、SONAME 和 ABI。用 readelf -d 检查 NEEDED 与 RUNPATH，nm -D -C 查导出。启动时找不到 .so，和构建时缺定义是不同阶段。

ABI 包括调用约定、名字修饰、对齐和对象布局。extern "C" 指定语言链接，不能让 C 理解 vector 或 C++ 异常。跨编译器插件边界可用不透明句柄配 create/destroy，约定谁分配谁释放。PImpl 把实现藏到前置声明背后：

```cpp
class Planner {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    Planner();
    ~Planner();
    Planner(Planner&&) noexcept;
    Planner& operator=(Planner&&) noexcept;
};
```

在 .cpp 定义 Impl 后再定义构造、析构和移动操作。默认删除器在执行删除处需要完整类型。声明析构抑制隐式移动，所以显式声明移动。PImpl 减少头文件依赖和部分布局变化，代价可能是分配和间接访问，无法自动保证全部 ABI 稳定。

C++20 命名模块用 export 声明接口、import 引入，和文本包含的宏传播不同。构建系统必须知道模块依赖和编译顺序，编译生成的模块接口产物通常依赖工具链。面试遇到大型项目，先追目标和编译选项，再追源码，不要只看文件名猜哪个实现生效。

---

[总导航](../README.md) · [下一章　定位错误与性能瓶颈](20-diagnose.md)
