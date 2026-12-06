#include <bits/stdc++.h>
using namespace std;

/**
 * 交互题
 * 需要使用 FastIO
 * 
 * 功能：
 * ask(args...)：发送询问并读取返回值，默认返回 int
 * ask<T>(args...)：指定返回值类型 T
 * answer(args...)：提交答案
 *
 * 复杂度：O(k)，k 为参数个数（按固定宽度整数计）
 */
template <class T = int, class... Args>
T ask(const Args&... args) {
    write('?', 0);
    ((write(' ', 0), write(args, 0)), ...);
    write();
    io.flush();
    T res;
    read(res);
    return res;
}
template <class... Args>
void answer(const Args&... args) {
    write('!', 0);
    ((write(' ', 0), write(args, 0)), ...);
    write();
    io.flush();
}