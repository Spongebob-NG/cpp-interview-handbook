# 14　迭代器和算法

[总导航](../README.md) · [上一章](13-indexes.md)

## 算法为什么收一对迭代器

`[first,last)` 包含 first，不包含 last。空区间两者相等，区间可在 mid 处切成两个不重叠的半开区间。last 可以比较，不能作为本区间内的元素解引用。不要从两个临时容器分别取 begin 和 end。

输入迭代器可能只能单遍读取，例如输入流。前向迭代器支持多遍，双向迭代器还能 --，随机访问支持常数时间跳转和求差，连续迭代器进一步保证元素地址连续。输出迭代器强调写入，如 back_inserter。deque 支持随机访问却不保证整体连续。list 不能传给 std::sort，它有自己的成员 sort。

```cpp
std::vector<int> v{4,-1,4,2,-3};
auto tail = std::remove_if(v.begin(), v.end(), [](int x){ return x < 0; });
v.erase(tail, v.end());
std::sort(v.begin(), v.end());
v.erase(std::unique(v.begin(), v.end()), v.end());
```

第一步将要保留的 4、4、2 稳定地压向前面，tail 指到索引 3，size 仍是 5，尾部元素有效但值未指定。第二步才销毁尾部。排序后变成 2、4、4，unique 只合并相邻等价元素，最后得到 2、4。若要保留原始首次出现的次序，应另用集合记见过的键。

## 二分要说出不变量

```cpp
std::size_t first_ge(std::span<const int> a, int key) {
    std::size_t lo = 0, hi = a.size();
    while (lo < hi) {
        auto mid = lo + (hi - lo) / 2;
        if (a[mid] < key) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}
```

C++20。假定升序，lo 左边都小于 key，hi 及右边都不小于 key。mid 小时可连同 mid 一起排除；否则 mid 可能正是答案，保留它作为右边界。区间严格缩小，空数组返回 0，全小返回 size。对 [1,3,3,7] 和 3，mid 依次为 2、1、0，返回 1。upper_bound 找第一个大于 3 的位置，结果为 3。

标准 lower_bound 的精确前提是相对查询条件已分区。普通链表也能用，比较次数是对数级，迭代器前进次数可能线性。map 要调用成员 lower_bound，它能沿树索引走。

## 从全排序改成取前 K

- 全部要有序用 sort，最坏 O(n log n) 次比较，典型实现内省排序。stable_sort 保证等价元素保留原顺序，有额外内存时通常更高效。
- 只要最小 K 个且内部有序用 partial_sort。只要分区，用 nth_element，平均线性，左边内部没有排序。K 超过长度时先截到长度，K 等于长度时可跳过分区。
- 数据持续到来且内存只允许 K 个，维护大小为 K 的大顶堆。新值更小才替换最大者，K 为 0 单独返回。时间 O(n log(K+1))。

## C++20 ranges 让筛选延迟到遍历

```cpp
struct Point { int x, cost; };
std::vector<Point> points{{1,9},{2,2},{3,5}};
std::ranges::sort(points, {}, &Point::cost);
auto cheap = points | std::views::filter([](const Point& p){return p.cost < 6;})
                    | std::views::transform([](const Point& p){return p.x;});
```

sort 的第二个参数用默认比较器，第三个参数把每个对象投影为 cost。遍历 cheap 得到 2、3。管道只组合操作，通常不会马上分配结果数组。这里视图借用 points，不能从函数返回指向局部 points 的这种视图。filter 还可能缓存首个匹配位置。若要修改底层容器，先完成遍历，必要时重新创建视图。

[验证边界](../examples/ranges.cpp) 枚举小规模有序输入，用标准 lower_bound 作对照。再想一想，若把 lo 更新改为 mid，哪一组输入会卡住？长度 1 且唯一元素小于 key 就足够。

---

[总导航](../README.md) · [下一章　失败路径也是接口](15-errors.md)
