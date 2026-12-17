# AHC048 Q20 長T：A/B/C GNU C++23 単一TU（静的凍結、未コンパイル）

## 保存したもの

元105単一TU 5e6da34106940d384d7e842bc53292d83b7e6a250a0ea1da3a67a82aec6437d4 を上書きしない。既知9で検証済みのQ20全1000の元は 085faa5f13f8b36f4fccd93143eeeaab2c23da879883cb670e5082a65e604901。別TUの既定・A相当 q16-portfolio は従来経路、研究時のAは元の凍結105二値 3d941c9128619216cc116c78a22994f48da146bd7a21c860f8d9314ea8ab0cbb をそのまま用いる。q20-shadow / q20-portfolio は N=20、H=1,000、K15–20、T≥24,000 のときだけ新しく適格。K4/5/6、短T、中Tq16に割り込まない。適格外はQ20準備なし、旧ルートと同じ時計・同じ候補列。事前条件、種、成功門は前の未知同時間規約から変更していない。

時刻起点は従来の入力前のsteady_clock。汎用doseの255msはずらさない。適格時のみ、旧palette終端1755ms、refit1815ms、terminal1849ms、tail1870ms。過ぎた後段は呼ばず、terminalの「残り×45%」を負にして渡さない。Q20は旧の完全出力を確定した後、最大480msかつ起点2350msまで。最後50msは出力用。B/Cは時計も旧候補も同一ロジック。初期から合法の純色出力を保持し、完成した旧汎用greedy/dose以降、その候補までの合法な盤面を保持。従来の旧探索を終えた実候補の選択は旧と同じ。短縮した汎用旧がAフル時計の出力と同じになるとは言わない。

## 追加枝

- 元Q20と同じ3色全探索、正の旧誤差順の全1000上限、最大32組、同じ整数射影・同じprefix梯子・27ロットのQ20真跨ぎ。途中prefixだけ完走しても、全予定が確定しなければQ20を採択しない。残量から得るO区間・実O/T、別丸めの整数費用を照合。4色が増えても材料を固定したり高D専用を導入したりしていない。
- **絶対時計と作業ログ**をsetup、3色、4色、操作会計、描画、旧証明、新証明、出力前に接続。候補探索のループは従来の work 通知を用いて一定回数でポール、描画は各H/batched命令でポール、旧出力認証も区切りを入れる。途中停止は旧バッファを壊さない。描画は最大Oとcapの前置ロット・壁各分類を別に数える。予算切れで上限を増やさない。
- 旧の最終バッファと採択候補は、公式と同じ種類の壁・容量・混色・注入・提供を別の400セル連結追跡で再生。binary64演算を各段 interval の外へ広げて、色誤差の一回丸めをそれぞれ単一整数に証明する。Q20は既存整数色費とも一致。体積や丸めが曖昧、証明時間不足、旧内部値と矛盾なら旧出力のまま。機械の未確認丸めを「±1まで」と仮定しない。将来の実入力では公式Rust＋独立再生で対照と照合する。この保守証明が現実的な時計に収まるかは未測定。
- BとCは候補のバッファと全検査を同じように保持し、最終採択bitだけBを遮断。Cは旧費用を厳密に下回る候補のみ。stdout発行前にも時刻を確認し、候補バイトを途中から書かない。OSが強制停止したときは完走扱いしない。
- TRACE048/RENDER048/RUN048は従来の旧候補。Q20LIVEで、旧候補経路と旧cost/body fingerprint、旧各位相の時刻、Q20の時刻/停止位相・3/4色処理・仕事・全梯子結果の有無・候補cost・Oと上限拒否・色証明・最終選択を出す。旧や候補の実時計揺れを出力選択の違いから分離する。stdout_usは送出時点の計数で外側プロセス実壁の代用にしない。

## 試験の契約（未実行）

QA用マクロで q20-live-unit の人工入口だけ有効。setup、3色、4色、物理描画、出力直前で同じQ20コードへ強制中断を入れ、Cで旧完成バイトを維持する。期限が既に切れた実steady_clock条件も人工で確認するが、経過秒を性能値にしない。3/4色の純粋な合成例の厳密改善、影Bの不採択、901同点維持、TちょうどとT+1、半整数付近の決め打ち禁止、候補体積/丸め、K14/15/20・T23999/24000境界を契約。人工のT24,000壁paddingはレンダラの上限検査だけ、本番経路では常にpad=0。QAマクロの固定仕事でのみ、非適格B/Cを旧105候補列・出力バイトと照合できる。適格を時計なしで実行する手段にはしない。

静的段ではピン付きソースの組立、唯一のmain、旧dose部の実バイト一致、追加時計の作用箇所、Pythonハーネス構文だけを確認。GNU C++23実コンパイル・人工QAの完走・時計の測定はしていない。このファイルの保存は実行承認ではない。

## 組立と将来の人工QA

元を変更せず、別stageで以下。まず静的組立のみ。

    set -euo pipefail
    W=/absolute/path/to/frozen-artifacts
    OLD="$W/q16-morton-port-root.9eDcdIQ4"
    WIDE="$W/q20-four-wide.fStIjZv5"
    python3 -B assemble_q20_live_matched.py --old "$OLD/q16_morton_single.cpp" \
      --qwide "$WIDE/q20_four_wide.cpp" --gate q20_live_clock.inc \
      --cert q20_live_score_certificate.inc --live q20_live_portfolio.inc --out q20_live_matched.cpp
    sha256sum -c Q20_LIVE_MATCHED_SHA256SUMS

親が後で人工のみ許可した場合、共用ロックとCPU6。O3 pragmaはソース内。元105の既定バイナリを新TUで置き換えない。

    exec 9</workspace/shared/ahc-matched-benchmark.lock
    flock -nx 9 || exit 73
    taskset -c 6 g++ -std=gnu++23 q20_live_matched.cpp -o q20_live_matched
    taskset -c 6 g++ -std=gnu++23 -DAHC048_Q20_QA=1 q20_live_matched.cpp -o q20_live_matched_qa
    taskset -c 6 python3 -B q20_live_artificial_check.py --base "$OLD/q16_morton_portfolio" \
      --qa ./q20_live_matched_qa > artificial-check.json
    flock -u 9

人工チェックの追加フラグは適格K15/20境界の導線を見るだけで、性能や正式採否ではない。公開データ除外は前登録の各台帳・全発行を後段の別stageで署名照合してから併合する。今回gen・台帳併合・実入力・公式採点・正式・Git書込みは未実施。
