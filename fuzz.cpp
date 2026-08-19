#include "map.hpp"
#include <map>
#include <iostream>
#include <cstdlib>
#include <cassert>
#include <vector>
#include <set>

using namespace std;

// Validate that in-order traversal of our map matches std::map
template<class K, class V>
bool validate(sjtu::map<K,V> &m, std::map<K,V> &ref) {
    if (m.size() != ref.size()) { cerr << "SIZE MISMATCH " << m.size() << " vs " << ref.size() << "\n"; return false; }
    // forward
    {
        auto it = m.begin(); auto rit = ref.begin();
        while (it != m.end() && rit != ref.end()) {
            if (it->first != rit->first || it->second != rit->second) { cerr << "FWD VALUE MISMATCH\n"; return false; }
            ++it; ++rit;
        }
        if (it != m.end() || rit != ref.end()) { cerr << "FWD LEN MISMATCH\n"; return false; }
    }
    // reverse
    {
        auto it = m.end(); auto rit = ref.end();
        if (m.begin() == m.end()) { /* empty */ }
        else {
            --it; --rit;
            while (true) {
                if (it->first != rit->first || it->second != rit->second) { cerr << "REV VALUE MISMATCH\n"; return false; }
                if (it == m.begin()) break;
                --it; --rit;
            }
        }
    }
    // count / find
    for (auto &pr : ref) {
        if (m.count(pr.first) != 1) { cerr << "COUNT FAIL\n"; return false; }
        if (m.find(pr.first) == m.end()) { cerr << "FIND FAIL\n"; return false; }
        if (m.at(pr.first) != pr.second) { cerr << "AT FAIL\n"; return false; }
    }
    return true;
}

int main() {
    srand(12345);
    for (int trial = 0; trial < 200; ++trial) {
        sjtu::map<int,int> m;
        std::map<int,int> ref;
        vector<int> keys;
        // insert random distinct keys
        for (int i = 0; i < 200; ++i) {
            int k = rand() % 300;
            if (ref.count(k)) continue;
            int v = rand();
            m.insert(sjtu::pair<int,int>(k, v));
            ref[k] = v;
            keys.push_back(k);
        }
        // shuffle and erase by iterator
        for (size_t i = 0; i < keys.size(); ++i) {
            size_t j = rand() % keys.size();
            int tmp = keys[i]; keys[i] = keys[j]; keys[j] = tmp;
        }
        for (int k : keys) {
            auto it = m.find(k);
            if (it == m.end()) { cerr << "trial " << trial << " find-before-erase failed for " << k << "\n"; return 1; }
            m.erase(it);
            ref.erase(k);
            if (!validate(m, ref)) { cerr << "trial " << trial << " after erase of " << k << "\n"; return 1; }
        }
        // now empty
        if (m.size() != 0) { cerr << "NOT EMPTY after all erase: " << m.size() << "\n"; return 1; }
        if (m.begin() != m.end()) { cerr << "begin!=end when empty\n"; return 1; }
    }
    cout << "ALL FUZZ PASSED\n";
    return 0;
}
