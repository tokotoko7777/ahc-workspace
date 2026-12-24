// 055  鏡文字の修復
#include "library/manacher.hpp"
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
  auto p = palindrome_radii(s);
  int l = 0;
  while (!p.is_palindrome(l, n)) ++l;
  cout << l << endl;
}
