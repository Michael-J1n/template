#include <bits/stdc++.h>
using namespace std;

/**
 * 重载 vector 输出，元素之间以空格分隔
 */
template<typename T>
ostream& operator<<(ostream& os, const vector<T>& a) {
    os << "[ ";
    for (int i = 0; i < a.size(); ++i) {
        if (i) os << ' ';
        os << a[i];
    }
    os << " ]";
    return os;
}

/**
 * 重载 bitset 输出，按照下标从小到大输出
 */
template<size_t N>
ostream& operator<<(ostream& os, const bitset<N>& b) {
    for (size_t i = 0; i < 10; ++i) {
        os << (b[i] ? '1' : '0');
    }
    return os;
}