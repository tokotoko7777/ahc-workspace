# AHC066: 搬出順のビームと、再登録可能性の検証

**未使用24ケース・同じ260msで、強化した1辞書対照6,102 → 6,043キー。** ビームを追加の順序近傍に置き換えた対照6,071にも勝った。差は小さいが、別未使用12ケースの通常単一ファイル（内部510ms）でも同時間対照3,592 → 3,540キーだった。本番2000ケースでの再現結果は下段。

## 旧本番版を出発点にした

- [main 9fb8153](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c4d/problems/ahc066) は `.gitkeep` のみ。関連の [pose routing](https://github.com/tokotoko7777/ahc-workspace/tree/b69f28ac27f1bdfc0e4cf829de16762ea408ae35)、[geometry templates](https://github.com/tokotoko7777/ahc-workspace/tree/84edb3f6302d8c76beb38d494282f833eb06cc74)、[joint order](https://github.com/tokotoko7777/ahc-workspace/tree/ab27a013bb996b3dd7467cde28b71b6d9a4307ff)、[official audit](https://github.com/tokotoko7777/ahc-workspace/tree/588082c3b7a07866a338ac201e65b2ac1887bab6) を確認。関連PRなし。過去の順序近傍の追加は未使用平均で0.875キー差にとどまり、昇格していなかった。
- 凍結旧版は `baseline.cpp`。旧ツール込みの単一ファイル `baseline_single.cpp` と候補のSHAは [凍結メモ](ACCEPTANCE.md)。候補先頭の共通処理が未使用24件で旧版出力をバイト単位で再現することも検証した。他の参加者のコード、解説、ブログ、動画は使っていない。

## 構造をふたつ変えて比較

### 再登録を「時間スロット」でなく姿勢間の辺として最適化

マクロAを使って前半を運び、Bを記録した直後はBだけを再生できる。登録動作も実際に移動するので、次の拾得／配達の途中で登録する場所を全姿勢から探す。辺のボタン費用は開始と終了を含め、展開費用はBの基本操作数。Bの動作列にAがそのまま現れる区間は `P` で再生しながら登録できる。前後の4方位も同時に最適化する。固定のA/B・固定配送順に対する二位相遷移で、開いたレジスタの二つ同時使用を仮定していない。

小規模400盤面・800条件で、配送段階×姿勢×登録済辞書の直接Dijkstraと一致。119条件では一辞書が固定されたときより厳密に短く、入れ子記録による追加短縮は10条件。しかし同じ壁時計では、辞書の組と登録姿勢を全探索する費用が重かった。開発16ケースでは強化単辞書3,653キーに対し、入れ子なし3,694、入れ子あり3,677、配送順も前後で分ける案3,690。別未使用24件でも入れ子あり6,155、強化単辞書6,102のため、再登録を既定にはしない。

### 配送順を、残り集合と終端方位を持つビームで探索

各ボールを直接かごへ運ぶ。登録済み辞書を使った直前のかごから次の拾得→配達までを、姿勢4×4のコスト行列へまとめる。同じマクロに対する何百もの配送順の評価で、移動の最短路を再計算しない。配送済みの集合・最後のかご・方位ごとの累積（ボタン数、展開手数）を持つ部分解を何本か残す。最初の一順を焼き続けるだけでは到達しづらかった枝へ進める。各順の方位DPによる再構成は厳密に一致したが、同じ「配送済み集合＋終点」の枝から方位分布を一本に絞るビーム自体は厳密ではない。さらに後続をならす近似下界は順位付けにだけ使い、厳密な枝刈りに使っていない。

展開Tと出力Tは別々に確認し、超える候補が最良解を置き換えることはない。最小ボタン数経路の中では展開が最少のものを選ぶが、より多く押して展開を抑える別経路をすべて列挙するPareto DPではない。

| 260ms、総ボタン↓ | 開発16 | 採否用の未使用24 |
|---|---:|---:|
| 元の凍結旧版 | 3,812 | 6,334 |
| 強化した1辞書・近傍探索 (arm 0) | 3,653 | 6,102 |
| 近傍再探索の追加 (arm 7) | 未テスト | 6,071 |
| 入れ子を許す二段再登録 (arm 2) | 3,677 | 6,155 |
| 辞書文字の変異のみ (arm 5) | 3,611 | 6,026 |
| **配送順ビーム・凍結採用候補 (arm 4)** | **3,590** | **6,043** |

- ビームは未使用で等時間のarm 0、7の両方に9勝12同3敗。arm 5は未使用の合計では17キーさらに軽かったが、開発では逆順、対arm 4は9勝6同9敗。凍結後の一比較だけで採用候補を取り替えず、次回の別シード用の対案に残した。
- 510msの別未使用12件では旧3,864、arm 0 3,592、arm 7 3,617、候補3,540。arm 0に10勝1同1敗、通常ビルド候補最大0.519057秒。腕の実行順を循環し、同一CPU上で逐次、公式採点時間をソルバ時間に含めない。
- 意味のある速度差を固定仕事で確認した。各配置で全く同じ48配送順について、姿勢の距離表を毎回作る対照と、その表の使い回しで得点・展開の全値が一致した。実測は作り直し6件計約1,157msに対し、共有約24.4ms。これは距離キャッシュの比較で、以前の本番版も一部でキャッシュを使っていたため、旧版全体との差ではない。
- 開発2巡・別未使用を合わせ376出力がすべて全箱搬出・両上限以内で、公式Rustと独立再生完全一致。

## 本番2,000ケース: 未達、仮想355位

| 公式本番の完全同一ケース | 旧版 | 候補 | 本番1位 |
|---|---:|---:|---:|
| 絶対ボタン数合計 ↓ | 504,280 | **454,161** | 比較基準には使わない |
| ケース共通最小値から集計した相対点 ↑ | 1,352,700,378,901 | **1,521,512,539,884** | **1,893,330,847,366** |

候補は元の最良から50,119ボタン（9.94%）短縮、1,967勝33同0敗。相対点は+168,812,160,983。各ケースの基準値は1件も更新しなかったが、候補を加えた共通基準で全員を再集計した。元の1,268人への仮想追加で355位／1,269、同点なし。首位との差371,818,307,482で **未達**。旧版の絶対・相対点は以前の凍結監査と一致し、候補の最大wallは0.558173秒。旧・新全4,000出力すべてが完全搬出・公式と独立で一致した。AtCoderへの提出は行っておらず、Git main昇格もしない。

固定8辞書・同じ順序初期化に限った診断でも、ビームは辞書別128本中101本の順序評価を更新し、各ケースの最短合法解合計3,853 → 3,742キー（16件中12件改善）。ここにはビームの試行時間を追加しているため、同時間の採否は上記の別比較を使う。

## 手元で再現する

標準PythonとGNU C++23。候補の追加ヘッダ、追加最適化オプションは不要。固定CPU番号がなければ `--cpu` を変える。時刻打ち切りの探索なので、スコアと出力SHAは負荷が異なると少し変わり得る。

```sh
curl -L https://img.atcoder.jp/ahc066/O25rQjiK.zip -o official-tools.zip
unzip -q official-tools.zip -d official
(cd official/tools && cargo build --locked --release --bin gen --bin vis)
bin=official/tools/target/release
for g in dev blind full; do "$bin/gen" "$g.seeds" --dir "$g"; done

python3 bundle.py | cmp - candidate.cpp
g++ -std=c++23 candidate.cpp -o candidate
g++ -std=c++23 baseline_single.cpp -o baseline_single
g++ -std=c++23 -DAHC066_FIXED=1 candidate.cpp -o common_final
g++ -std=c++23 -DAHC066_ARM=0 candidate.cpp -o full0
g++ -std=c++23 -DAHC066_ARM=7 candidate.cpp -o full7
for a in 0 2 4 5 7; do
  g++ -std=c++23 -DAHC066_MS=260 -DAHC066_ARM=$a candidate.cpp -o blind$a
done
python3 verify.py "$bin/vis" blind blind.seeds new_blind.csv ./baseline_single ./common_final ./blind0 ./blind2 ./blind4 ./blind5 ./blind7
python3 verify.py "$bin/vis" full full.seeds new_full.csv ./baseline_single ./full0 ./full7 ./candidate
python3 summarize.py new_blind.csv new_full.csv
g++ -std=c++23 phase_test.cpp -o phase_test && ./phase_test
g++ -std=c++23 library-proposal/test.cpp -o codec_test && ./codec_test
g++ -std=c++23 speed_test.cpp -o speed_test && ./speed_test < dev/0000.txt
g++ -std=c++23 beam_ablation.cpp -o beam_ablation && ./beam_ablation < dev/0000.txt
```

`candidate_phase.cpp` は再登録の開発版（0〜3の腕）、`candidate_structural.cpp` は構造比較の開発版（0/4/5/6の腕）。どちらも `-DAHC066_MS=260 -DAHC066_ARM=N`。公式本番の取得URL、取得物のSHA、比較方法は [公式証跡](OFFICIAL_EVIDENCE.md)。[汎用部品案](LIBRARY_FEEDBACK.md) と [具体的な次の仮説](NEXT_EXPERIMENT.md)、[ケース別明細](case-results/) も収録した。
