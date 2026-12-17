# Morton最近傍：既製点の時計対照（実行前stage）

これは先に凍結した人工precomputed tape-live 6本だけの実行器と記述集計。**このstageでは計時・メモリ・コンパイル・公式入力・Gitは一切実行していない。** 元105位相当版、C++ソース・二値・上流台帳、既存nativeランナー・不通過の判定は変えない。

## 起動範囲と監査

- 上流 `bound-plan.json` SHA `60f0b44996673453f8bc45222a4549549e4a0bb5e8a1d86ef96fc80b4936650e`、C++二値 SHA `1a8c036ad89ceb85643d99c345337f4b2b73797dca4b278fb2f8d4fb3b25f3d7`、C++ source SHA `9ddade96edcd7d40e79f042183bb06e8e8991640612bf13d797885a73727e747` と元の人工13厳密検証ログを照合。事前台帳 `tape-live-six-preregistered.json` SHA `ae31e7651354f7e09373c2882bc7e71a9bc323d9e72dbebb7c1c491b6ebec88d` は不変、48ペアを元行順から読み取る。
- 実行可能なのは **q16全6本 × 4ブロック × build/query × old-tape-live/new-tape-c64-live = 96起動**。phase・腕・テープ・方向・回数・期待digestを凍結台帳と照合し、実際のspawn直前にも許可リストを検査。native、no-clock、wide、flat、小N、メモリ、別binary、追加引数はこのツールでは起動不可。CLIはphaseと連続するブロック範囲を指定するだけで、個別の腕や入力を選べない。
- nativeランナーと同じ実共有FD（CPU6、他の重い仕事を止めてから）、同じ外部timeout（子はsoft≤45s、kill猶予2s）、別承認の窓の総時間上限、pidfdを使った受動待機、環境変数、証拠・stderr保存をそのまま使う。全build→全query、4ブロックのAB/F・BA/R・BA/F・AB/R、各反転でテープ順も反転。1ペアの間にロックを解放しない。通常3本、stress3本を全て回し、時計が悪かった入力を後から除かない。
- raw stdout/stderr（空も含む、未起動は別）、SHA、生時計/親ロック日時、host/boot/core、strictバイナリとソース、CPU6、実行順・仕事量を残す。元nativeと同じ監査構造が、欠測・重複・計時上限超過・非空stderr・順乱れ・比較条件の変更を判定不能にする。欠測を別runで埋め直さない。
- `port_tape_tools.py` は既存nativeのsource SHAを照合して静的に派生させるだけ。runnerの差分はarm scope、spawn前ガード、表示文。`summarize_tape.py` は既存の窓/時系列/ロック/raw/厳密結果照合を再利用し、算式・表示だけ別の `tape_descriptive.py` へ分離。どのスクリプトも元のファイルを書き換えない。

## 記述集計

- 各ブロックでbuild壁・CPUの16回中央値を取り、破棄は別列。queryは24周の生nsを**実測問数で割って1,000倍**し、先に各テープの与えた全1,000問×24周と一致を確認。4ブロックで各腕の中央値、同ブロック新/旧比の中央値、腕別中央値の比を壁・CPUの両方で別集計する。
- 通常3本の各腕の中央値の和はbuildとqueryを別々に表示し、stress 3本は各テープの値を出す。buildとqueryを足した採用門・速度の合否をここでは設けない。完全な96起動なら `complete_descriptive`、不足・不一致は `unjudged`。**nativeの3%門や不採用を変更しない。**
- 任意の `--native-summary`（そのsha指定必須）があれば、元の正規native集計から同条件の*q16各テープについて*旧native→旧tape、新native→新tapeをbuild/queryの別表で出す。別の窓なのでこの率は参考。旧のbboxがK原色→N点、新の配合物化やquery境界が異なるなど複数の差があり、時間差を単一要因へ帰属しない。時計の時間帯も異なる。ハッシュ・全96・機器/boot・過去の窓など不明なら参考を「利用不可」とし、tape本体の記述は変えない。自然ケース・順位・本番時間・他ホストへの一般化はしない。

## 別承認後のコマンド形式（今回は実行していない）

    FROZEN=/absolute/path/to/prepared-artificial-benchmark
    sha256sum -c SHA256SUMS
    python3 -B static_and_toy_qa.py "$FROZEN"   # 凍結ファイル読取り＋人工算式のみ
    python3 -B run_tape_window.py "$FROZEN"     # preflightのみ／実行権限なし
    python3 -B run_tape_window.py "$FROZEN" \
      --authorize-window --phase build --blocks 0 1 2 3 \
      --window-id approved-tape-build --isolated-confirmed --limit-s "$APPROVED_BUILD_SECONDS" \
      --out "$NEW_TAPE_BUILD_LOG_DIR"
    python3 -B run_tape_window.py "$FROZEN" \
      --authorize-window --phase query --blocks 0 1 2 3 \
      --window-id approved-tape-query --isolated-confirmed --limit-s "$APPROVED_QUERY_SECONDS" \
      --out "$NEW_TAPE_QUERY_LOG_DIR"
    python3 -B summarize_tape.py "$FROZEN" "$NEW_TAPE_BUILD_LOG_DIR" "$NEW_TAPE_QUERY_LOG_DIR" \
      --native-summary "$OPTIONAL_NATIVE_RESULT" --native-summary-sha "$OPTIONAL_NATIVE_SHA" > result.json

任意参照が不要なら最後の2オプションを両方省略。窓の出力先は別名・未作成（親ディレクトリは存在すること）。窓を分ける場合は、同phase内を計画順の連続ブロックにし、既に実行した枠に重ねず、全実行窓を集計器へ渡す。CPU/排他を持つ他タスクと重ねない。外枠や枠取りは親が別に承認する。
