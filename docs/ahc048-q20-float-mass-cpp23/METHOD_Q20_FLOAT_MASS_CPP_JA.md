# AHC048 Q20: 孤立C++23の分子量包絡、人工検証だけ

現ソルバや提出ファイルには組み込まない。既存旧証明、Q20探索、分母、索引、480ms、公式ツール、自然・本番データは触らない。ソースモデル内のstrict採択を試すのはselftestだけ。`audit`は盤面を出力せず `official_pin=0 adopted=0` と記録する。

## 根拠と境界

- [公式問題](https://atcoder.jp/contests/ahc048/tasks/ahc048_a?lang=en)、[公式ZIP](https://img.atcoder.jp/ahc048/lI5DXOAV.zip) SHA256 `109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb`、公式 `lib.rs` SHA `06d45723d5927c0a7cee6cf0eebc7fcdef739e602c585b6137eec82bb6e5a762`。算術は入力parse、mix、State::apply、compute_score_details。任意環境の `powi(2)` 精度を仮定してはならず、公式ビルドの演算列pinはこの段階で未済。前回のPython証明を独立対照にする。
- 読み手のBFSで壁操作後の連結を再計算し、1/20gの色別整数を保存・分割・合流する。純色のみ整数分割、乾いた注入、厳密20単位の提供、色別供給/提供/残量、座標とO≤T/Hを検証。数学誤差は `sqrt(s)/200`、`s≤12e12`、倍率1e12、平方根を整数isqrtで上下から挟む。s×1e24は128bit未満、杯の累積も128bit内。数学丸めは機械丸めと別。
- GNU C++23、ソース内O3/no-fast-math/fp-contract=off。binary64・FE_TONEAREST・FTZ/DAZ非有効を実行時確認し、noinline/volatileで基本四則の各結果をbinary64に確定させる。公式ソースの体積の演算順は積→除算、和、差maxのとおり。容量1の乾いた注入でだけ、0≤v≤1/2から `RN(v+RN(1−v))=1` を満たすことを再チェック。条件を満たさない場合は拒否。
- v×濃度の**実数積**を包絡する。非負の混合分母Sと各軸の分子候補nに対して `|S·RN(n/S)−n|≤2^-53|n|+2^-1074 S` を外向きに評価するので、結合で微量を割らず、ゼロ推定もしない。分割や提供の残量で既知旧量が1/40未満なら濃度[0,1]の証明から質量[0,v']をもち、正の残量を捨てない。既知旧量が十分な時だけ比の外側を取る。提供でのみ≈1以上の既知の体積を分母に使い、元の濃度が機械表現可能なのでRNの単調性で囲む。
- 機械sqrtはlibmの値を仮定せず、f64を最大53bit仮数×2^eに分解。平方根の格子を選ぶと格子変換後の被開平数は最大106bit整数。整数isqrtと `4x vs (2k+1)^2` のmidpoint比較で最近接偶数を選ぶ（いずれも108bit以内）。半整数最終丸めはfloatに0.5を足さず、非負数のfloorと小数との差で判定。Rustのpowiを1回の積としたモデル内の結果で、公式等価を保証済みとはしない。

## 固定する人工テスト

前回署名した人工計画6件（全H1000）を、入力/生出力SHA照合後に使用。乾燥反例、微量を移送、微量を残して容量1で補充、既存混色を純色でパディング、0.00015丸め境界、1:2の非整数分割。C++の数学整数と機械包絡を独立Pythonと照合。各人工のスコア区間はPythonと同一、C++のscaled包絡はPythonの厳密包絡を含むことを要求。ghostの第40手後体積のbitと第2杯の正の赤成分も照合。丸め境界は数学3・parse2・両入力由来[2,3]のまま拒否。1:2分割は整数証明域外として `integer/split_quantum`、一般の競技WAとは扱わない。

別のC++ selftestでは、同じ得点だが物理バイトが違う旧の維持、旧証明なし、公式ビルドpinなし、parse/整数/機械parse由来/機械両由来/最終境界の強制停止、例外、実T上限、末尾の不正巨大数、丸め曖昧時の計12旧保持を確認。人工だけのstrict正例1件で選択分岐そのものを確認。数学・機械側の範囲・ロックの有無を旧証明に混ぜない。

## 再現

前回公開パックのPythonファイル（`q20_integer_failure_replay.py`, `q20_ieee_mass.py`, `prove_q20_machine_artificial.py`, `prepare_q20_official_artificial.py`）、`planned-official-artificial-cases.json`、既存 `safety.out` を使う。公式ソルバ実行や前回不保存の22候補は不要。現在の共通ロックを親が確認してセットし、空きCPU6を同じ実ロック内で使う。以下では時間を測定しない。read-only環境ではバイナリやfixtureを書かず、親の許可済みstageで行う。

```bash
# LOCK は親が確認済みの共有実ファイル。
export PYTHONPATH="$PREVIOUS_ARTIFICIAL_PY"
export PLAN PREVIOUS_SAFETY_OUT
(
  flock -x 9
  taskset -c 6 g++ -std=gnu++23 q20_float_mass_artificial.cpp -o q20-float-mass-artificial
  taskset -c 6 python3 -B compare_q20_cpp_artificial.py \
    ./q20-float-mass-artificial "$PREVIOUS_SAFETY_OUT" "$PLAN" cpp-evidence
) 9<"$LOCK"
sha256sum q20-float-mass-artificial cpp-evidence/readback.json
```

追証は分ける。Rustの公式人工照合と公式のビルド条件確認が未済なら採用は保留。C++の人工成功を時間性能や自然の完走率に外挿しない。入力・出力・証拠の署名を保つ。
