# 途中版の保存

各パッチは `incumbent.cpp` を出発点とする。試す時は公開用の最良ファイルを変えず、別の作業ディレクトリに出力する。

```bash
patch -s -o ../experiment.cpp incumbent.cpp experiments/mixed-v1.patch
g++ -std=gnu++23 ../experiment.cpp -o ../experiment
```

- `mixed-v1`: 二色2ブロックを走らせ、先に着く巣で天面から帰すだけ（`-DMIX_KIND=1`）、または出発側の分割を許す（`-DMIX_KIND=2`）。開発28の490ms。探索が残り枠を使い切らないことがあった。
- `fast-only`: 必要な反転の偶奇だけ探す。固定の同じ作業で両偶奇版と照合。同色追加へ残り時間を再利用する。
- `partial-only`: 余った駒を単色の別ルートに組み直す候補を追加（`-DMIX_KIND=3`）。純同色だけの追加探索（`-DMIX_KIND=0`）・新しい同色解を構成し直す対照（これに `-DMIX_FRESH_CONTROL=1`）と比較する。部分候補は最終採用せず。
- `revisit-v4`: 小規模な窓内順序DP（`-DMIX_KIND=4`）を追加。この版に760msとモード4を既定設定したものが凍結済み `candidate.cpp`。

各腕の結果は親ディレクトリの開発CSV（`dev.csv`、`pilot.csv`、`finaldev.csv`）。最後の採否には `held.csv`、`extra.csv` だけを用いた。過去の他者解は実験に含めていない。
