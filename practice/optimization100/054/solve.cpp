// 054  繰り返し模様の原版
#include "library/prefix-function.hpp"
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace std;

int main() {
  ios::sync_with_stdio(false);
  cin.tie(nullptr);
  string s;
  cin >> s;
  int n = s.size();
  int p = n - prefix_function(s).back();
  cout << (n % p == 0 ? p : n) << endl;
}
