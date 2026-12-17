# native-live時計対照：実行前stage

AHC048由来の人工比較に限る。C++の先行した厳密一致は13テープ、622,524点・7,792問合せ。既存のbound-plan、C++ソース、二値ファイル、公式版、ヘッダは一切変更しない。このstageからベンチの **計時/RSSの起動はしていない**。行ったのは人工数値での集計式・出力契約の単体QAのみ。

- 保護するbound-plan SHA `60f0b44996673453f8bc45222a4549549e4a0bb5e8a1d86ef96fc80b4936650e`、同二値 SHA `1a8c036ad89ceb85643d99c345337f4b2b73797dca4b278fb2f8d4fb3b25f3d7`、C++ソース SHA `9ddade96edcd7d40e79f042183bb06e8e8991640612bf13d797885a73727e747`。
- 既検証の人工全13のstdout/stderr、ソース一式とテープSHA、親のEXACT_FREEZEとlock記録を事前/集計時に照合。計時の対象はそのうち有色のnative-live **6テープ×4ブロック×旧新×build/query＝96起動**。bound-planから元のcommandを直接使い、予定と異なる順・digest・対象を拒否。小N、線形、width、memory、その他の計測腕はここでは起動しない。
- Linux固定CPU6、共用flockの実排他を取れなければ0件で中止。他のCPU負荷実験を止めたことを担当が確認してから実行。各窓はbuildかquery一方、ブロック連続（1以上）で個別承認。全build→全queryの順。窓を分ける場合も各テープの2腕はFD内で連続。AB/F、BA/R、BA/F、AB/Rを変えず、反転ブロックはテープ順も逆。予算の都合で不足が出ても分母は96。既に起動した腕の再計時で穴埋めしない。ロックbusyで起動0の待機は観測と区別して別保存。
- 各起動はGNU timeout soft≤45秒、KILL猶予2秒。窓の承認総上限をmonotonicで監視し、残量から子のsoft上限を制限。親が別のGNU timeoutをさらに外へ付けてもよい。その場合はrunの承認枠の方が短く、捕捉と解放に猶予を置く。共有ロックFDは子watchdogにも継承され、Pythonが中途で強制終了しても実子が終了するまで解放されない。Linux pidfdとsignal pipeで子の終了を受動待機し、通常の計時区間で監督PythonはCPU6へ周期wakeしない。計測はC++の区間内CPU/壁ns、Pythonとtimeoutの時刻は順序/外枠の証拠で、速度には足さない。
- 窓のraw stdoutと**空でもstderrを常に保存**。各SHA・バイト数、固定cmd・実args、時刻（Unix ns＋同ブートmonotonic ns）、FDのdevice/inode・取得・解放、CPU affinity、ホスト/boot/topology/実行環境、実計算回数、停止や失敗の理由まで残す。未起動はログの有無をstderrが空だったとは呼ばない。旧や影が負けたから辞めるという動きはしない。
- RSS/メモリは既存bound-planの別台帳で、別承認・別ログ・別集計。dropも個々の値と中央値は出すが、build＋queryには加えない。投入する先行データは人工であり、公式入力の探索、正式ソルバの最適化、本番の速度、TL余裕、別CPUに一般化しない。

## 事前の判定式

各 (テープ、腕、ブロック) でbuildの16回中央値と、**実測問合せ数**で規格化したqueryの `総ns × 1000 / 実測問数` を足す。CPUについても別に同様。C++ログのpasses=24と実測件数=24×そのテープの1,000問合せを検査し、不一致は実時間が出ても失敗。各腕の4ブロック中央値が、そのテープの1 build＋1,000 queriesの測定値。最終比の検定に丸めはせず、有理数で判定して小数は表示用。

1. 通常3本（K15 cloud、K17 corners、K20 cloud）の各腕中央値を足した新/旧の壁比が **≤0.97**。
2. 各通常テープで**同じブロックの新/旧壁比4本の中央値が≤1**。
3. 通常3本を同様に合計した **CPU比が<1**（同点は通過ではない）。
4. stress 3本（slim/hot/same）は各テープの**新の4ブロック壁中央値÷旧の4ブロック壁中央値≤1.10**。同ブロック比4本の中央値も別に全部表示する。差があっても採否に使う式を変えない。
5. 96起動すべて完全な生ログ・同条件・同順・同じ検証済み二値。欠落、重複、時計上限超過、非空stderr、出力件数の違い、順違反、lock/ホスト違い、未完窓では **未判定**。門に届かないだけの合法完走はこの事前門を不通過と明記。

通常とstressの時間は合算しない。各blockのbuild本体、破棄、queryも個別に記載。人工固定テープの反復は独立新規例ではなく、「この人工q16通常形状・この実行条件で」のみ速度を主張できる。

## 後続の実行形式（本stageでは未実行）

    STAGE=/absolute/path/to/prepared-artificial-benchmark
    python3 -B run_native_window.py "$STAGE"           # 契約チェックだけ。ロックもベンチも起動しない
    python3 -B run_native_window.py "$STAGE" \
        --authorize-window --phase build --blocks 0 1 2 3 \
        --window-id approved-build --isolated-confirmed --limit-s "$APPROVED_BUILD_SECONDS" \
        --out "$NEW_BUILD_LOG_DIR"
    python3 -B run_native_window.py "$STAGE" \
        --authorize-window --phase query --blocks 0 1 2 3 \
        --window-id approved-query --isolated-confirmed --limit-s "$APPROVED_QUERY_SECONDS" \
        --out "$NEW_QUERY_LOG_DIR"
    python3 -B summarize_native.py "$STAGE" "$NEW_BUILD_LOG_DIR" "$NEW_QUERY_LOG_DIR" > result.json

出力親ディレクトリは先に準備し、各窓の出力先自体は未作成・別名で。分割時はblockと出力/窓idを重複させず、全窓を集計器へ渡す。集計器はベンチを起動しない。不足を含む場合はexit 2でJSON `unjudged`。通過/未達の完走はいずれもexit 0でJSONのstatusを読む。

人工数値だけを再検算する場合：

    sha256sum -c SHA256SUMS
    python3 -B test_formula_toy.py

このQAには時間・CPU6・共有ロックや公式入力・二値の起動は不要。
