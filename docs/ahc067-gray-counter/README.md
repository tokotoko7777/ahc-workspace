# AHC067: グレイコードを強制する、扉17枚の連鎖

未使用24件・同じ260msで、前の方式を同時間まで延ばした対照 **87,111,205 → 268,610,283点、24勝**。入口から玉座までの最短行動数は5,950 → 1,149,102（24件合計）。元の旧版は89,206,720点。本番150ケースは公開確認できないため、首位超えは **未判定**。

## 何を変えたか

- [main 9fb8153](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc067) は `.gitkeep` のみ。[bridge-detours 5799ad6](https://github.com/tokotoko7777/ahc-workspace/tree/5799ad6db455dd0d973d5fcdea14cb56a32f98d2/problems/ahc067) と [wall-exchange 822e683](https://github.com/tokotoko7777/ahc-workspace/tree/822e6835f0772872f57224924e02be8bace7e852/problems/ahc067) を確認。関連PRなし。後者を凍結旧版とした（ソースと橋ライブラリのGit blob hashesまで一致）。
- 旧版は永久閉扉の配置で迷路を細め、幹の橋ごとにスイッチへ最大1回寄り道させた。寄り道回数は使用スイッチ数に比例する。それに対し今回は **同じスイッチを繰り返し押さないと後続スイッチに届かない** ようにした。
- 始点から玉座へ行く幹と、そこに接続する枝を橋で分離する。半分の扉は幹の橋でビット0を要求、もう半分は枝で同じビット1を要求する。枝には次のビットを反転するスイッチを置く。

```text
入口区画          次の区画            次の区画
  S0 ──[ b0=0 ]───●──[ b1=0 ]────────●── … ──[最高位=1]── 玉座
    └[ b0=1 ]S1   └[ b1=1 ]S2        └ … 
```

`Si`（i≥1）には、下位i−1個のビットが全て0、直下のビットだけ1で到達できる。自身のスイッチは、自身の0扉より手前にあるので、奥へ行ってから下位を反転して条件をごまかせない。枝の扉は本物の橋なので別入口もない。従って、各ビット状態では **ビット0** と、もし存在すれば **最下位1の直上のビット** だけが反転可能。グレイコード `g(t)=t xor (t>>1)` の前後とちょうど一致し、全0と最上位のみ1はその一本道の両端になる。

9ビットを使うと、玉座までに **最低511回の押下** が必要。512状態の間に同じ区画を何度も往復させられる。幹に初期開の扉8枚、枝に初期閉の扉8枚、最後に初期閉の扉1枚の17枚。第10種類は静的閉鎖用。

## 評価を毎回 2^K 状態でやらない

反転列は必ず `0, 1, 0, 2, 0, 1, 0, ...`。押下回数はビットiが `2^(k−1−i)`。連続する押下地点の移動は、一方が必ず `S0` なので、全手数は次の和で厳密に評価できる。

```text
d(入口,S0) + d(S0,玉座) + (2^k-1)
+ Σ_{i=1..k-1} 2^(k-i) × d(S0,Si)
```

ここで距離は静的閉鎖だけの盤面。途中の扉はすべて橋なので余分な閉扉は近道にならず、必須の次押下地点への経路が到達可能な際の最短距離は変わらない。先に押して戻る操作も状態経路上の逆戻りを増やすだけ。枝内の最遠点だけを使え、`S0`と同じ枝に`S1`は置かない。幹の枝を前方から増やすDPは「前の往復重みを2倍して次の往復を加える」。静的閉鎖を変えた場合にこの構造を再抽出した。440の合成版・試験条件で式は独立の物理状態BFSと一致。グレイコード前後だけが許されることも131,070状態で確かめた。

## 何を残し、何を切ったか

| 開発16、同260ms | 得点 ↑ | 最短手数合計 ↓ではなく、長いほど良い |
|---|---:|---:|
| 旧方式・高速な閉鎖探索 (arm 7) | 58,109,139 | 3,976 |
| 連鎖＋従来の閉鎖再試行 (arm 1) | 178,193,691 | 730,428 |
| 連鎖＋閉鎖の高速化 (arm 6) | 178,446,162 | 738,510 |
| **連鎖＋最頻往復区間の切替え (arm 8)** | **178,876,471** | **751,542** |

- 無作為の全域木や単純な辺交換だけでは、このグレイコード構造を使えても従来の静的閉鎖再試行に届かなかった。開発の木主体 arm 2/3 は176,236,088／176,134,867点で不採用。候補は木に固定せず、最も往復する `S0↔S1` や次の `S0↔S2` の通路に対し、開けた辺と閉じる辺の交換を誘導した。
- ただし別未使用24件・短予算では、構造は同じで交換せず再試行を増やす arm 6 が268,873,118点と、候補より262,835点高かった（候補10勝14敗）。基礎連鎖の改善は強い一方、**短予算では交換の優位が別ケースに移っていない**。凍結後の結果だけで評価し直す版を選ばず、arm 6も再現できるように残した。
- 10ビット案は、静的閉鎖に使う扉を、両端から絶対に開かないことが領域条件で証明できる扉へ置き換える。合成72条件で常閉扉ありの最大ビット例が成立。実データでも未使用seed 67121910で10ビット・33,781手、同ケースの9ビット再試行は26,135手だった。一方、未使用全体ではarm 4が262,786,527点で9ビット候補に届かない。通常には採用せず、根の直近の閉鎖を先に解決する次仮説に残した。
- 静的閉鎖の候補評価を固定次数4、byte閉鎖フラグ、親を不要な探索では書かない配列BFSへ。8盤面×4回の同じ仕事は、乱数・閉鎖辺まで完全一致し、合計 **2.42倍** 高速。開発16件では閉鎖再試行が322→537回、交換候補を含むarm 8は958計画を評価した。

## 通常ビルドと公式配布ケース

- 単一ファイル・GNU C++23・内部1,680msの別未使用12件。旧固定44,570,895点、旧方式の等時間44,866,069点、9ビット再試行のみ135,111,770点、候補 **135,640,502点**。旧等時間には12勝。候補は短時間とは逆に、再試行のみを528,732点上回った。候補の最短手数合計は617,616。候補最大wall **1.707737秒**。
- 公式配布seed 0–99・同260ms。旧固定372,417,286点／26,494手 → 旧等時間364,609,993点／25,086手 → 候補 **1,118,849,470点／4,747,684手**、旧等時間と旧固定に各100勝。候補100/100が9ビット。短い予算では元の旧版のほうが旧等時間より総点は良いが、どちらにも勝った。本番150とは別の得点。
- 開発2巡、別未使用、配布を合わせ **692出力**で到達可能・配置合法・公式Rustと独立C++ parity BFSとC++の予測手数が完全一致。未使用24の旧版再現用腕（旧固定7本をそのまま実行する構成）も旧版をバイト単位で再現した。時間は各腕をケースごとに交互実行し、プロセス起動を含め、採点は含めない。

## 再現

Linux・GNU C++23。Pythonは標準ライブラリのみ。候補は単一ファイルで追加最適化オプション不要。CPU番号7/8がない環境では `--cpu` を変更する。時刻打切りのため負荷により探索回数や出力ハッシュは多少変わる。

```sh
curl -L https://img.atcoder.jp/ahc067/BpPfrS30.zip -o official.zip
unzip -q official.zip -d official
(cd official/tools && cargo build --locked --release --bin gen --bin vis)
bin=official/tools/target/release
for g in dev blind full; do "$bin/gen" "$g.seeds" --dir "$g"; done

python3 bundle.py | cmp - candidate.cpp
g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 baseline_single.cpp -o baseline_single
g++ -std=c++23 scorecheck.cpp -o scorecheck
g++ -std=c++23 -DAHC067_FIXED=1 candidate.cpp -o common_final
for a in 6 7; do g++ -std=c++23 -DAHC067_ARM=$a candidate.cpp -o full$a; done
for a in 1 4 6 7 8; do
  g++ -std=c++23 -DAHC067_MS=260 -DAHC067_ARM=$a candidate.cpp -o blind$a
done
python3 verify.py "$bin/vis" ./scorecheck blind blind.seeds replay_blind.csv ./baseline_single ./common_final ./blind1 ./blind4 ./blind6 ./blind7 ./blind8
python3 verify.py "$bin/vis" ./scorecheck full full.seeds replay_full.csv ./baseline_single ./full6 ./full7 ./candidate
python3 verify.py "$bin/vis" ./scorecheck official/tools/in distributed.seeds replay_distribution.csv ./baseline_single ./blind7 ./blind8 --cpu 8
python3 summarize.py replay_blind.csv replay_full.csv replay_distribution.csv

g++ -std=c++23 structure_test.cpp -o structure_test && ./structure_test
g++ -std=c++23 speed_test.cpp -o speed_test && ./speed_test < dev/0000.txt
g++ -std=c++23 library-proposal/test.cpp -o gray_test && ./gray_test
```

初回試作 `candidate_nine.cpp`、木・10ビットまでの開発 `candidate_basics.cpp`、高速化と誘導交換を試した `candidate_development.cpp` を保管。[凍結手順](ACCEPTANCE.md)／[公式証跡](OFFICIAL_EVIDENCE.md)／[ケース別明細](case-results/)／[次の具体案](NEXT_EXPERIMENT.md)／[汎用補助の案](LIBRARY_FEEDBACK.md)。
