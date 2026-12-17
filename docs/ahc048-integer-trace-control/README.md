# AHC048: 整数枝が同じ候補と仕事を使うことの固定検証

本番116位相当を維持。本資料は[独立48件の不通過](../ahc048-dose-residue-independent/README.md)を上書きしない。短Tの唯一の悪化例では分数候補なし・DP試行0だった。壁時間停止による揺れが仮説であり、今回確かめるのは**時刻を固定仕事に置き換えた同じ候補列の一致**であって、その悪化の因果の断定ではない。

## 固定する対象

新規公式gen11件。少色で分数なし4（K6/T52,000/D1,800）、短Tで分数なし4（K17/T9,000/D800）、分数が使える3（K12/T64,000/D2,400）。失敗例のseedや入力には合わせていない。整数の暖機18政策・追加48政策を全て完走させ、終端の再割当・色の置換・仕切りも同じ仕事で最後まで実行。候補列の各政策と結果を指紋に含め、最後は全操作をバイト比較。整数解と、整数＋補正前分数の最良（同じ実行の対照）を別に出力した。通常の別実行の強い旧とは違う対照であり、実力の同時間測定ではない。

- 11件の全3腕で暖機18、試行66、完走66、終了理由 `finite-policy-limit`。候補列と整数incumbent指紋、全整数出力が一致。終端処理のログの処理件数も一致。
- 分数なし8件は整数・対照・最終出力の全バイト一致。候補と影は分数補正を走らせていない。
- 分数あり3件のケース合計は整数733,899（全腕同じ）、同じ実行の補正前最良234,685、補正後220,712。**整数を置き換えて得たものではない。**
- 11件×3腕×3出力種別で99ファイル。重複内容は1回ずつ、計17種類すべて公式Rustと独立の採点が一致。

GPU等の時間差により違う候補で打切ることは、実際の上限時間つき実験には残る。今後は分数案が完成していれば早く補正し、整数に固定50msを先取りしない案を比較。共通の整数incumbent、同じ実行の未補正出力、別実行の強い旧の3つを混同しない。負対照のばらつきは、実行前に定めた複数回の時刻つき試験で別に示す。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run bin official
curl -fsSL https://img.atcoder.jp/ahc048/lI5DXOAV.zip -o official/tools.zip
echo '109dae9526eb761204d32060e6c8ef791688809be9eea5d1d9821ff1e5c402eb  official/tools.zip' | sha256sum -c
unzip -q official/tools.zip -d official
cargo build --locked --manifest-path official/tools/Cargo.toml --release --bin gen --bin vis
tar -xzf results/artefacts.tar.gz -C run
g++ -std=c++23 src/trace_solver.cpp -o bin/trace_solver
python3 src/trace_fixed.py run/retrace run/trace-no-k run/trace-no-t run/trace-dose
cmp run/retrace/trace-no-k.0000.residue.out run/trace11/trace-no-k.0000.residue.out
```

`src/trace_solver.cpp` は単体ファイル。旧の本番比較とは別の研究用ログを付けた。CLI `[old|shadow|residue] 48 出力接頭辞`。コード内pragma O3。分数本番最良と先の同時間候補は変更していない。

## 生出力の再照合

別保管のアーカイブは `ahc048-integer-trace-control-20261217.tar.gz`（SHA256 `c2ac5145e6d7fc4a230f03c4317a02c7e55f343326ea35bc3f3b3bb4952dca72`）。再照合するときに `results/artefacts.tar.gz` へ配置。Gitには全明細・再現ソース・元のSHA一覧を残す。
