# AHC048 Q20: 公式Rustの算術列をpinした分子量の保証

状態: **人工モデル照合まで。実機の公式ビルド・採用・自然・時計は未実施**。索引、480ms、探索、4色候補、warm、旧の証明と既定は不変。前回の新証明拒否22腕は新バッファが保存されていないため、後付けの採点は行わず、新しく設計した人工と以前の保存済み出力だけを再生した。

## 根拠と厳密な保証の範囲

[公式問題文](https://atcoder.jp/contests/ahc048/tasks/ahc048_a?lang=en)からの[公式ZIP](https://img.atcoder.jp/ahc048/lI5DXOAV.zip) SHA256 `109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb`、`lib.rs` SHA `06d45723d5927c0a7cee6cf0eebc7fcdef739e602c585b6137eec82bb6e5a762`。L94〜で入力parse、L194〜はジェネレータ内部の整数×1e−5という別形式、L302〜でmix、L331〜で注入→提供→壁、L427〜で総合のround。算術列を変更・公式ソースを転載せず、使った範囲を以下に対応付けた。

- 体積は色と独立するため、初期0からソースと同じ順序で二進64bit最近接偶数を**有理数→整数格子への丸め**で模擬。1〜400の面積は正確なf64。連結は生バイトから別BFS、幾何のID割当は局所番号とは無関係。加算・減算・積・商の順は固定、splitは整数面積による乗算を先に丸め、整数合算面積による除算を後に丸める。濃度は旧色をコピー。提供は公式の閾値（`RN(1−RN(1e−6))`）と同じ判定、提供後は `max(0,RN(v−1))`。真の実数量0と機械量0を区別する。
- 注入は独立整数再生で真の乾燥を確認し、さらに機械体積 `0≤v≤1/2` だけを十分条件として認める。容量2以上なら公式の `w=RN(cap−v)` は1より大きく、常に1g分岐。容量1なら `w=RN(1−v)∈[1/2,1]`、`|w−(1−v)|≤2^-54`。`v+w` の最も低い場合は1の下側midpointでRN ties-to-evenにより1、上側は次のmidpoint未満。よって **混合分母Sと公式の格納体積capが同じ1** となる。条件から外れれば未証明。飽和分岐だからといってS=capを一般に仮定しない。
- 各色軸は濃度ĉを持たず、公式量vとの**実数積** `m=v·ĉ` の包絡を持つ。公式mixは `S=RN(v1+v2)`、`n=RN(RN(m1)+RN(m2))`、`ĉ'=RN(n/S)`（S≤0では初期色）。S>0なら `|S·ĉ'−n|≤2^-53·|n|+2^-1074·S`。公式演算順に対するこの上界を厳密有理数で計算し、両端を外向きの二進64格子に置く。極小の正Sでも濃度除算をしない。S=0 と分かったときだけ質量0。通常枝で `ĉ∈[0,1]` は、RNの単調性から各積≦対応体積、和のRNも≦S、商のRNも≦1という帰納法。したがって分割/取り出し後も、旧機械体積v<1/40なら商を作らず `m'∈[0,v']`。これは残量を0扱いする経験則ではない。既知のv≥1/40では有理数 `m' = m·v'/v` で挟み直す。
- 提供だけは機械量が1に十分近いことを証明してから、濃度 `m/v` の包絡を取り、f64に入る端点への切り詰めを用いる。距離二乗3項、左からの和、sqrt、順次E加算、scaleと正の半整数roundを別に再生する。平方根は整数の二乗／midpoint比較でRNを実装。整数物量に基づく数学誤差を別に挟んで差の外側区間を記録する。入力は既知のparse値、必要な場合はgen直後の内部f64値との和包絡として二者を別比較。genは実際に起動しない。
- [Rust f64::powi](https://doc.rust-lang.org/std/primitive.f64.html#method.powi)と[LLVM powi](https://llvm.org/docs/LangRef.html#llvm-powi-intrinsic)の一般仕様だけでは任意の基盤の丸めを固定できない。ここでの機械モデルは **該当公式ビルドで定数2のpowiが1回のbinary64積になり、再結合・FMA・FTZがない**という条件付き。公式crate・実コンパイラ/フラグから当該算術列を確認するまでは「公式得点証明」と呼ばない。`powi2_lowering_probe.rs`は将来の軽い前点検にすぎず、実crate確認の代わりにならない。
- 採択十分条件（このコードでは一切採択しない）: 旧v1の公式区間証明が元の単一整数と一致、独立整数物量とpin済み機械側が同じ単一整数、厳密改善、実合法性、完全出力、締切。半整数をまたぐ、入力由来双方で値が違う、数学値が機械値と違う、公式ビルドpinなし、追加作業余裕なしのいずれも旧保持。旧証明を緩めない。

## 新しい人工と、保存済み人工だけの結果

分子量の外向き証明と、ソース式を別に直訳した単一値binary64の人工参照を照合。後者だけは公式の正の分母への除算をそのまま行うので、証明には用いない。符号・丸めmidpoint・subnormal・平方根の独立な検査も実施。

| 人工 | O/V | 数学 | conditional機械包絡 | 事実 |
|---|---:|---:|---:|---|
| 乾いた5手の反例＋純色999杯 | 2,003/1,000 | 1 | [1,1] | 旧体積証明は真に乾いた5手目で拒否 |
| 新: 微量の分割→隣へ移送→2セルへ別色を補充 | 2,040/1,000 | 1 | [1,1] | 40手目後は実数0gだが機械 `2^-51` gが残る |
| 新: 微量が入った1セルへの飽和分岐補充 | 2,039/1,000 | 1 | [1,1] | 同じ微量を、異なる容量分岐で検査 |
| 新: 1軸0.00015差、parse | 2/1 | 3 | [2,2] | scaled 1.5−2^-52。数学と異なるため拒否 |
| 同じ境界、gen内部演算の値 | 2/1 | 3 | [3,3] | scaled 1.5＋2^-52。生成試験はしていない |
| 同じ境界の二由来包絡 | 2/1 | 3 | [2,3] | 単一でなく拒否 |
| 既存の混色6杯 | 74/8 | 241 | [241,241] | 旧体積拒否の61手目で双方とも正の機械残量 |
| 既存の単色2種 | 各2,000/1,000 | 1 | [1,1] | 既存一次から1出力ずつ照合 |

新しい微量人工は20連結セルを4×5さらに単セルにする純色分割。左から19回再結合した後の機械量が `1+2^-51`。提供後に残った値を面積1:19で分割し、隣へ送る例／送らず容量1で補充する例を別々に検証。第2杯の赤成分は単一値の参照で **2.2204460492503132e−17**、0ではない。両方のscaled誤差包絡の上端は `0x1.618dab0184067p-42`。証明はその微量を切り捨てず、整数費用が現在の意味で1と分かる。以前の混色6杯の61手目も、機械量の `0x1.fc07f01fc07f0p-60` と `0x1.1dc47711dc477p-56` をゼロにしない。別の1:2分割は **1/20証明域外**で、一般の競技WAと断定しない。

## 再現

`q20_integer_failure_replay.py`の前回固定SHA `9c27f54c4cb1ab925bdbd63d4d43465bdd950ee27651caf0c18921a9bc1fd48a` を同階層に置きます。公式ソースはSHA確認にだけ読み、公式ソルバや実入力は使いません。

```bash
python3 -B prove_q20_machine_artificial.py \
  --official-lib "$OFFICIAL_TOOLS/src/lib.rs" \
  --previous-safety-out "$PREVIOUS_SAFETY_OUT" \
  --matrix-evidence "$MATRIX_EVIDENCE" >machine-artificial.json
sha256sum machine-artificial.json
```

将来 Rust を使える環境で、まず静的な lowering を調べる場合のみ（コンパイル開始の順番は親と調整）:
```bash
rustc -vV
rustc --edition=2021 --crate-type=lib -C opt-level=3 \
  --emit=llvm-ir powi2_lowering_probe.rs -o powi2_lowering_probe.ll
# これは単独probe。実crate側の結果を別に調べる。
cargo rustc --offline --release --manifest-path "$OFFICIAL_TOOLS/Cargo.toml" \
  --lib -- --emit=llvm-ir,asm
```
該当距離・mixの `fmul`/`fadd`/`fdiv`、sqrt、`fast`/`contract` flags、ターゲット、丸めモード/FTZ、そもそもの公式環境と同一のビルドかを保存する。未一致なら止める。今の人工モデルの一致を、未取得の本番実行体、自然分布、時間性能、未保存の候補、順位へは外挿しない。

### 公式Rustの人工照合（手順のみ。Rust実行はまだ）

6件を事前固定して、全て N20/K4/H1000/T=4000 の人工形式にした。乾燥、ghost移送、ghost容量1、既存混色6杯+純色994杯、丸め境界+純色999杯、証明域外の1:2分割。最後の1:2は公式上合法と予想するが整数証明から除外。受入基準は生出力ごとの整数、O/V/H、float誤差の包絡内、両ghostの第40手後の体積2^-51と第2杯CMYの機械値まで。局所採点が全一致しても自然・順位・参加者比較・採用には進めない。

`q20_official_artificial_driver.rs` は別リンクした公式 `tools` の公開 `parse_input`、`parse_output`、`State::apply`、`compute_score_details` しか使わず、実装をコピーしません。書き込み先をすべて新規にし、Rustが利用でき、実行を別途確認した後だけ以下を実施。タイム計測・自然seed・genは無し。

```bash
# $OFFICIAL_TOOLS はZIPを展開した公式crateのルート
sha256sum "$OFFICIAL_TOOLS/src/lib.rs"
python3 -B prepare_q20_official_artificial.py prepare "$PREVIOUS_SAFETY_OUT" official-fixed-artificial
export CARGO_TARGET_DIR="$PWD/official-target"
cargo build --offline --release --manifest-path "$OFFICIAL_TOOLS/Cargo.toml" --lib
rustc --edition=2021 -C opt-level=3 q20_official_artificial_driver.rs \
  --extern tools="$CARGO_TARGET_DIR/release/libtools.rlib" \
  -L "dependency=$CARGO_TARGET_DIR/release/deps" -o q20-official-check
mkdir official-artificial-logs
for c in dry ghost_transfer ghost_capped mixed6_padded half_padded nonintegral_domain; do
  ./q20-official-check "official-fixed-artificial/$c.in" "official-fixed-artificial/$c.out" \
    >"official-artificial-logs/$c.log" || break
done
python3 -B prepare_q20_official_artificial.py verify official-fixed-artificial official-artificial-logs
```
ローカル公式ビルドのソースSHA・Rustバージョンとtarget、ログを保存してください。公式本番相当のbinary/コンパイラ条件が別途確認できない限り、全ケースの公式等価を約束しません。
