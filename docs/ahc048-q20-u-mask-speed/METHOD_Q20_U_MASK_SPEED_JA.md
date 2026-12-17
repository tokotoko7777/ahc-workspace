# AHC048 Q20 Uマスク: 人工固定仕事の性能計測・事前固定

状態: **手順・ソース凍結のみ。未コンパイル、未生成、未計測**。構造検査の既存結果 readback SHA `f403e489ee004cb124cba814e489e3ac43b9869ad8350e5775cc165bcb5f8a1a` は速度の証拠ではない。Aは前段の独立400セルBFS、BはU鎖mask。両方を同一GNU C++23 TUにし、整数物量・機械包絡・nextafter・sqrtを1バイトも変えず、同じ `prove` を呼ぶ。正式・自然seed・公式ツール・実戦solver・480ms枠には触れない。

## 固定入力

1. 保存混色6杯。既出の人工 `safety.out` SHA `fc1ba3687b124dcb27afbd305ded21d85d53e09371b77060f28bbb7efbf8264f` を読み、O74/V8/H6/W60の生出力 SHA `3dfdb7341fef16672c27f0aeaa168685a3a6391efb34edc8489698b618525bbc`。旧からのconditionalスコア241。
2. 別人工 `shape1000`。公式genでなく C++ 内のK7・CMY固定整数、正重み和20の固定配合表を旧Q20物理で描く。先頭192に混色168・純色24（4色96）、残り808は同じ正規バス原点へ純色。H1000/T16000/D120。正確なレシピのCMYに3軸固定偏差を足し、非零の誤差評価を残す。数学的に既知のconditional得点は 149667+120(V−1000)、描画上界O6485。これは結果を見て選んだ分布ではなく、固定形の動作負荷の人工標本。期限比較へ外挿しない。

`prepare` は時計を呼ばない。新ケースの入力と配合列はレンダラより前に保存し、完成した生出力はscope/証明より前に保存。合法形に合わない・範囲が一致しない場合は両腕共通の準備失敗を記録し、計測へ進まない。同じバージョンで都合よく別人工へ置換しない。成功時だけ、入力/出力・配合のSHA、O/V/H/W、各独立チェックサムを2ケースとも書き出してpinしてから時計フェーズを起動。

## 比較する区間

rawの読み取り・共通typed命令列への変換・元の独立BFSでの事前照合・固定形の契約判定は計時外。両腕は同じ順序・同じtyped命令列を走らせる。組み込まれている合法性を保つ内部guardは残し、比較及びチェックサムは時計後。

| 区間 | 時計内 | saved6の1行あたり仕事 | shape1000の1行あたり仕事 |
| --- | --- | ---: | ---: |
| construction | 新規インスタンスの初期化まで。Aは初期BFS、BはSupport構築＋初期mask/容量 | 128 | 128 |
| connectivity | 初期化済みから型付き命令を全消費、局所イベント/最終容量を発行。両腕のPlan領域は共通に計時外でreserve | 16 | 2 |
| pipeline | 新規構築、イベント生成、同じ整数証明・parse/両由来の機械証明。Planのreserveを含む | 8 | 2 |

constructionのcoldは毎回新規オブジェクトの意味で、キャッシュの冷却はしない。各反復に別の出力スロットを用い、時計の前後でcompiler barrierを置く。時計の中でA/Bの一致確認やhash/log作成をしない。旧BFS独立原本からのreferenceに対し、時計後にすべての反復で(初期400セル、または全イベント及び最終容量、さらに証明の整数/浮動端点bit)を区間に応じて照合。各腕の参照一致と独立チェックサム一致の両方が必要。構築/連結/証明を足して本番の時間と呼ばない。旧出力の別証明、入力解析、出力生成、探索を含まない。

## 順序・時計・失敗

- 同一コンパイル実体、同じCPU6単独affinity、同一の実共有lockを保持。fixtureは表の順、次に区間は表の順。各fixture/区間でAとBを各1単位の**無計時ウォームアップ**。その後 `ABBA, BAAB, ABBA, BAAB` の4ブロック。2×3×4×4=96計測行、12warm行。成功した場合の計測反復は合計4,544、A/B各2,272。仕事量は固定なので秒数を見て変更しない。
- wallはsteady_clockでループの直前～直後。CPUは同じループを包含するCLOCK_THREAD_CPUTIME_ID（2回のwall時計呼び出しとごく小さい境界処理も含む）。ログ出力、照合、チェックサム、affinity検査は時計外。測定器の固定オーバーヘッドを恣意的に引かない。CPUとwallを別に残す。
- warmは両腕を残し、一方でも失敗なら測定しない。計測ブロックで不成立/一致失敗/例外が出ても、残る同じブロックの4腕順を保持してから全体を打ち切る。成功腕だけで速度比を出さない。外側打切りはprepare30秒、clock90秒（試行選別ではない）、timeoutも標準出力/標準エラーを残す。落ちた版・原ログを保存し、修正版は別SHA。都合の良い計測だけの取り直し無し。
- 4ブロックそれぞれ、`合計B / 合計A` の比をwall/CPU別に記録し、中央値と全範囲を出す。固定人工のpipeline速度信号と言えるのは、両ケースでwallとCPU双方の中央値<1、かつそれぞれ4中3ブロック以上Bが小さい場合のみ。pipelineを満たさず連結の同条件だけ通れば「連結だけ」、その他は差未確定。いずれも自然ケース、公式得点、採用には外挿しない。

## 再現（親のGo以降のみ）

原本 `q20_u_mask_lab.cpp` SHA `ec8ac755f8806ff3cf62ca791b684183ac07d1ad3d8229043fcfdb264eb1cc33`、旧Q20物理を含むwide SHA `085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901`。ASCIIファイルは凍結台帳のSHAに合わせる。コード生成は時計を起動しない。統合はしない。

```bash
python3 -B bundle_q20_u_mask_speed.py --topology "$PREVIOUS_TOPOLOGY_TU" \
  --renderer-wide "$FIXED_Q20_WIDE_SOURCE" --out q20_u_mask_speed.cpp
sha256sum q20_u_mask_speed.cpp
(
  set -e
  flock -x 9
  taskset -c 6 g++ -std=gnu++23 q20_u_mask_speed.cpp -o q20-u-mask-speed
  taskset -c 6 python3 -B run_q20_u_mask_speed.py \
    ./q20-u-mask-speed "$PREVIOUS_SAFETY_OUT" fixed-speed --lock-devino "$LOCK_DEVINO"
) 9<"$LOCK"
```

実ロックの同一記述子9とdevice:inodeをrunnerでも検査する。本手順を凍結した担当はソース組立・署名確認までで、人工入力、リンク、時刻測定を起動していない。
