#include "map.hpp"
#include <iostream>

// Corner 1: end() iterator remains valid after inserts; --end() gives last element.
void corner1() {
    sjtu::map<int, int> map;
    auto iter = map.find(0); // end iterator
    for (int i = 0; i < 10; ++i) map.insert({i, i});
    auto temp = iter;
    std::cout << "C1:" << (--temp)->first << '\n';
}

// Corner 2: type with no default constructor; --map.end() works; erase(--map.end()) works.
struct no_default_constructor {
    int x = 0;
    template <typename T>
    no_default_constructor(const T &) {}
    no_default_constructor(const no_default_constructor &) = default;
    bool operator < (const no_default_constructor &t) const { return x < t.x; }
};
void corner2() {
    sjtu::map<no_default_constructor, no_default_constructor> map;
    for (int i = 0; i < 10; ++i) map.insert({"42", 42});
    std::cout << "C2:" << (--map.end())->second.x << '\n';
    map.erase(--map.end());
    std::cout << "C2size:" << map.size() << '\n';
}

// Corner 3: iterator invalidation semantics during erase loops.
void corner3() {
    sjtu::map<int, int> mp;
    auto x = mp.insert({666, 1}).first;
    for (int i = 0 ; i <= 114514 ; ++i) mp.insert({i, i});
    while (x != ++ -- mp.end()) mp.erase(x++);
    std::cout << "C3a:" << mp.size() << '\n';
    for (int i = 0 ; i < 10 ; ++i) mp.clear();
    x = mp.insert({19198, 1}).first;
    for (int i = 114514 ; i >= 0 ; --i) mp.insert({i, i});
    while (x != -- ++ mp.begin()) mp.erase(x--);
    std::cout << "C3b:" << mp.size() << '\n';
}

int main() {
    corner1();
    corner2();
    corner3();
    return 0;
}
