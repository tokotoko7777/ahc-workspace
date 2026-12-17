# AHC048：得点証明器の連結判定をBFSからU鎖へ（固定人工）
同一GNU C++23バイナリ、同じ入力・命令列・算術・一CPU。保存混色6杯と人工1,000杯の2件だけ。96計測行・12暖機行、4,544計測反復。各反復の判定とイベント・整数・機械包絡ビットが参照に一致。採用・自然・本番相当順位の更新なし。

| 人工 | 旧BFS→U鎖の証明パイプライン（各腕の1反復壁時間中央値） | 事前固定のブロック比 B/A の中央値（壁／CPU） |
|---|---:|---:|
| 混色6杯・壁60 | 0.953→0.102ms | 0.1083／0.1072 |
| 1,000杯・壁2,730 | 43.953→5.120ms | 0.1145／0.1146 |

両人工の壁・CPUで4/4ブロック短縮。連結だけは壁で元の1.62%／0.94%。対して初期構築は壁で2.45倍／2.36倍遅い。パイプラインは描画、探索、入出力、旧出力の別証明を含まないため、ソルバ全体の速度ではない。測定条件、失敗時の扱いは[事前規約](METHOD_Q20_U_MASK_SPEED_JA.md)、[全計測と照合](evidence/benchmark-readback.json)と生ログは evidence。凍結JSONは実行前の状態、実行後は RUN.stdout を参照。合成に使った原本は[U鎖の小実験](https://github.com/tokotoko7777/ahc-workspace/tree/9420d712f1b746bdc5a5d22e26f4e6150c10ccfe/docs/ahc048-q20-u-mask-artificial)および[全杯版の固定ソース](https://github.com/tokotoko7777/ahc-workspace/tree/e2dbd9eb113fe25aabe6ee14d9037826d076db52/docs/ahc048-q20-four-wide-known9-fixed)。原本TUは各方法の生成手順に従って組み立てる。
