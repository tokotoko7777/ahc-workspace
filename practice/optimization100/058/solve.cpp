// 058  照明パネルの得点
#include "library/xor-basis.hpp"
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  int n;
  unsigned x;
  cin >> n >> x;
  XorBasis<unsigned> b;
  while (n--) {
    unsigned v;
    cin >> v;
    b.insert(v);
  }
  cout << b.maximum_xor(x) << endl;
}
