// 初顔合わせの通常版と「6人先取」を比較。全公演を毎回再採点する。
// g++ -O3 -std=gnu++23 pairs.cpp -o pairs && ./pairs <六人劇のdataへのパス>
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
using namespace std;
using Cast = array<int, 6>;
vector<vector<Cast>> shows;
int w[288][288], last[288][288], now;
int grade() {
  ++now;
  int z = 0;
  for (auto& night : shows)
    for (auto& a : night) {
      int value = 100;
      for (int i = 0; i < 6; i++)
        for (int j = 0; j < i; j++) {
          int x = a[i], y = a[j];
          if (last[x][y] == now) value = 0;
          last[x][y] = now;
          value = min(value, w[x][y]);
        }
      z += value;
    }
  return z;
}
int main(int argc, char** argv) {
  if (argc < 2) return 1;
  cout << "seed,method,roles,trials,better,best_delta,night,show1,show2,role_"
          "names\n";
  for (int seed = 1000; seed <= 1011; seed++) {
    string k = string(argv[1]) + "/" + to_string(seed);
    ifstream in(k + "/input.txt");
    int n, d;
    if (!(in >> n >> d) || n != 48 || d != 8) return 1;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++)
        for (int x = 0; x < n; x++)
          for (int y = 0; y < n; y++) in >> w[j * n + y][i * n + x];
    for (string name : {"main", "six"}) {
      ifstream answer(k + "/" + name + ".txt");
      shows.resize(d);
      for (auto& night : shows) {
        int m;
        if (!(answer >> m)) return 1;
        night.resize(m);
        for (auto& a : night)
          for (int i = 0; i < 6; i++) {
            answer >> a[i];
            a[i] += i * n;
          }
      }
      int z = grade();
      for (int r = 1; r <= 3; r++) {
        int cnt = 0, up = 0, best = -100000, t0 = 0, x0 = 0, y0 = 0;
        string role;
        for (int t = 0; t < d; t++) {
          auto& v = shows[t];
          for (int a = 0; a < int(v.size()); a++)
            for (int b = 0; b < a; b++)
              for (unsigned m = 1; m < 64; m++) {
                if (popcount(m) != r || (r == 3 && (m & 1)))
                  continue;  // 3役は補集合も同じ組
                auto change = [&]() {
                  for (int j = 0; j < 6; j++)
                    if (m >> j & 1) swap(v[a][j], v[b][j]);
                };
                change();
                int gain = grade() - z;
                change();
                cnt++;
                up += gain > 0;
                if (gain > best) {
                  best = gain;
                  t0 = t + 1;
                  x0 = b + 1;
                  y0 = a + 1;
                  role = "";
                  for (int j = 0; j < 6; j++)
                    if (m >> j & 1) role += "ABCDEF"[j];
                }
              }
        }
        cout << seed << "," << name << "," << r << "," << cnt << "," << up
             << "," << best << "," << t0 << "," << x0 << "," << y0 << ","
             << role << endl;
      }
    }
  }
}
