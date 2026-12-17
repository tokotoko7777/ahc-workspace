# AHC061：相手の予測が当たっても、点が伸びるとは限らない

**正式な最良は [205位相当版](../ahc061-conditional-epsilon-root-risk/)**。本番3,000件の共通基準で 1,725,773,248,502 点。首位 cuthbert 2,424,026,986,327 点まであと 698,253,737,825 点。本番3,000件は再実行しておらず、順位は更新していない。元の[公式順位](https://atcoder.jp/contests/ahc061/results)の1位は、過去の候補を追加する前の基準で2,424,667,397,941点。[基準値の照合](../ahc061-conditional-epsilon-root-risk/OFFICIAL_EVIDENCE.md)。

**結論：先読み中の抽出の誤りは確認したが、得点改善としては不採用。** [凍結後77件の採点](TRIALS.md#事前条件で棄却正式評価なし)で2人戦12件をそのまま守り、多人数65件は旧版比+0.58%（37勝28敗）。同じ時間で探索を増やした旧版比では+2.08%だったが、自然分布で−2.64%、3〜4人戦で−7.26%。5〜8人だけ抜き出して採用はしない。公式と独立採点は462対話すべて一致した。

相手の首位が動く場面を見たくて、相手同士は独立に、こちらの候補手の間では同じ相手行動を使い、衝突後に毎回もう一度首位を選び直した。開発36件で、1手の損得の誤差は 540.69 から 395.16 に減った。一方で、最初の分岐で誤差が減った27件のうち11件は、ゲーム全体ではむしろ損をした。

もう一つ、旧版の先読み中に限って相手のランダム行動率の抽出に偏りがあった。補正すると推定平均は 0.104 から 0.302 になり、粒子から計算した期待値に一致する水準に戻った。根の再選択だけで +5.43%、抽出の補正だけで +6.12% だったこの36件で、両方を入れたら −3.58%。併用の既定化は見送った。

別の多人数32件で同じ時間を使い、旧版自体の探索を強くすると、最大再選択は −3.93%、抽出だけの修正も −0.99%。後者は19勝13敗のため、一つの候補として[未使用での判定条件](FREEZE.md)を事前に固定した。

- [どこが厳密で、いつ探索が分岐したか](PROOF.md)
- [後から積んだ点がどこで失われたか](TAIL.md)・[次の手：攻撃後に元のマスへ戻る利点](FRONTIER.md)
- [同じケースでの対照実験](TRIALS.md)・[個別結果](results/)
- [汎用ライブラリ改修案](LIBRARY_FEEDBACK.md)・[公式資料と凍結元](INSPECT.md)
- [継続手順](NEXT_EXPERIMENT.md)

## 再現

```bash
bash reproduce.sh check
# 公式ZIPを展開した tools、空の作業先、固定するCPU番号
bash reproduce.sh dev /path/to/tools /tmp/ahc061-rival 0
bash reproduce.sh proof /path/to/tools /tmp/ahc061-rival 0
bash reproduce.sh front /path/to/tools /tmp/ahc061-rival 0
bash reproduce.sh speed /path/to/tools /tmp/ahc061-rival 0
```

Linux、GNU C++23、Python 3.10 以上、Rust、Bash、taskset が必要。計時をほかの作業と分離するときは共通ファイルを環境変数 `AHC061_LOCK` に設定する。CPU差や時間制限で探索本数が変わる場合があり、時間切れの有無と出力ハッシュを併記した。

## 凍結後の再現

[未使用での事前条件](FREEZE.md)を読んでから、次の手順を実行する。ここでの候補は本番採用版ではない。実行時の時間制限で探索本数が変わったときは、保存したスコアとの完全一致を保証しない。

```bash
# 保存表そのものの整合性。ソルバもネットワーク接続も不要。
python3 -B check_saved.py
# 入手済みの公式ツール、空の作業場所、使用可能なコアを指定。
for step in build generate run gate; do
  bash frozen.sh "$step" /path/to/tools /tmp/ahc061-hold 0 || break
done
python3 -B paired.py /tmp/ahc061-hold holdout
python3 -B verify_tapes.py /tmp/ahc061-hold/runs /tmp/ahc061-hold/inputs /tmp/ahc061-hold/runs --holdout
```

- `candidate.cpp` は単独で `g++ -std=gnu++23 candidate.cpp -o solver` を実行できる。実対話には公式の `tester` が必要。入力ファイルをソルバへ直接渡さない。
- 公式の100手の公開情報と、各ターンの同時手の記録から独立採点する。元のテスタの表示と、ソルバが記録した最終スコアのどちらか一方でも異なれば、実験を停止する。
- 本番は[公表されたファイルと SHA 一覧](../ahc061-conditional-epsilon-root-risk/OFFICIAL_EVIDENCE.md)と、[元の3,000件の照合表](../ahc061-conditional-epsilon-root-risk/results/authentic/)が必要。`authentic.py` は未使用の判定を再計算し、全条件が真でなければ入力作成から拒否。`relative.py` で今回の候補も加えた同一分母を使用する。未使用不通過なら本番を再計測しない。

### 読み方の注意

`old` は保護している正式版、`strong` は多人数に追加の本数を与えたもの。開発での `shadow` は根の再選択を計算するだけなのに対し、凍結後はその候補が追加する処理を計算しても参考値にしか使わない対照とした。いずれも短縮回数が異なると、方策が同じでも対話が変わりうる。この場合、影のスコアだけで方策の純粋な効果を主張しない。
