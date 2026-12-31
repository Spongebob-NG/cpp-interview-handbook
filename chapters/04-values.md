# 04　推导和移动

[总导航](../README.md) · [上一章](03-functions.md)

## 类型回答“是什么”，值类别回答“这个表达式怎样使用对象”

```cpp
std::string s = "map";
std::string&& r = std::move(s);
std::string a = r;
std::string b = std::move(r);
```

1. s 是对象名，表达式 s 是左值。`std::move(s)` 大体相当于转换为去引用类型的右值引用，得到将亡值。这里 r 只是绑定 s，尚无第二份字符串。
2. 即使 r 声明为右值引用，名字表达式 r 仍是左值。初始化 a 选择拷贝，s 内容未变。
3. 最后一行才给移动构造函数机会。它可能接管缓冲区，也可能复制短字符串的内部字符。标准库对象移动后一般有效但状态未指定，除非具体接口另有保证。可以重新赋值，不能假定字符串为空或仍可取 front。

左值和将亡值都有对象身份，合称泛左值。纯右值如 `42` 或 `std::string("map")` 用来计算值或初始化结果对象。纯右值与将亡值合称右值。“能写在赋值号左边”不可靠，例如 const 对象的名字是左值却不可赋值。

## 你看到的两个括号会改变返回类型

```cpp
int n = 7;
const int& cr = n;
auto a = cr;              // int
auto& b = cr;             // const int&
auto&& c = n;             // int&
auto&& d = 7;             // int&&
decltype(cr) e = n;       // const int&
decltype((n)) f = n;      // int&
```

按值 auto 通常去掉引用和顶层 const，数组会退化；auto& 保留被引用对象的限定。decltype 对无括号名字和无括号成员访问取声明类型，其他情况按表达式类别取 T&、T&&、T。`decltype(d)` 是 int&&，`decltype((d))` 却是 int&。`auto x{1}` 为 int，`auto y = {1}` 为 initializer_list<int>。

`decltype(auto)` 把上述规则用于推导返回值。C++20 中 `decltype(auto) bad(){ int x=1; return (x); }` 返回悬垂引用。转发包装器若要保留被调函数的引用返回，必须先保证来源寿命。普通 auto 返回值常常更合适。

## 泛型包装为什么不能直接 move

```cpp
void sink(const std::string&);  // 观察
void sink(std::string&&);       // 可以消费

template<class T>
void relay(T&& arg) {
    sink(std::forward<T>(arg));
}
```

| 调用 | T | 形参折叠结果 | 选择 |
|---|---|---|---|
| `relay(s)` | string& | string& | 观察 |
| `relay(std::move(s))` | string | string&& | 可消费 |
| 传 const string 左值 | const string& | const string& | 观察 |

引用折叠只有 && 遇到 && 才得到 &&。这里 T 由调用推导，T&& 是转发引用。`const T&&` 和已固定类模板参数的 `Box<T>::put(T&&)` 都不具备该推导规则。直接写 arg 永远作为左值传递，写 move 会错误地允许消费调用者的左值。forward 依靠 T 恢复调用者提供的类别。不要两次转发同一资源并假定两次都能取到原内容。

## 返回局部对象要不要加 move

```cpp
Widget make1() { return Widget{}; }
Widget make2() { Widget w; return w; }
Widget make3() { Widget w; return std::move(w); }
```

C++17 起第一种同类型纯右值直接构造结果，即使禁用拷贝和移动也可以，析构函数仍须可访问且未删除。第二种有资格做 NRVO，标准允许省略，未省略时有隐式移动规则。第三种失去 NRVO 条件，一般多此一举。返回成员变量时要另判，例如 `get() &&` 中明确移动成员通常有意义。

**面试陷阱**　对 const string 执行 move 得到 const string&&，普通移动构造接收非 const 右值引用，结果常落到拷贝。只有移动、没有拷贝的类型则可能直接无法编译。

[可运行实验](../examples/values.cpp) 用重载返回值和 static_assert 验证上述推导。试把 forward 换成 arg，观察哪条断言失败。

---

[总导航](../README.md) · [下一章　类如何维持不变量](05-objects.md)
