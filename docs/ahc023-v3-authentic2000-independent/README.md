# AHC023 V3 独立再検算（本番と同じ公開2,000入力）

公式の[問題文・公開seed](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a?lang=ja)に従い、既存の公式入力、候補の出力、Rust公式採点器と別実装Pythonの判定を、もう1本のC++で照合。入力や最良ソルバは再実行・変更しない。1,744,660,975点、2,000/2,000勝、2,000合法、公開909人の得点列で7位相当。公開本番1位1,782,120,500との差37,459,525。新規のオンライン提出ではない。比較は入力順・公式計算の一致であり、V1との経過時間は別計測のため速度改善とは言わない。

旧V1専用検査は入口に接する区画を空に固定していた。公式はその区画で栽培しても構わない。V3検査では入口の外に仮想頂点を1つ置き、入口区画とだけつなぐ。植え付けは当月開始時の開放グラフで距離降順（途中区画の植え付け前に奥へ到達）、収穫は収穫日が来た区画を発見順に開けるBFSで順序を構成する。入口区画を塞ぐ作付け・収穫は拒否し、入口を先に収穫して奥へ通る同日ケースは許す。V1のコードと結果は変更しなかった。

```sh
g++ -std=gnu++23 verify_authentic_independent_with_outside.cpp -o /tmp/ahc023-independ-check
ulimit -c 0
python3 test_entrance.py /tmp/ahc023-independ-check
python3 audit.py /path/to/reproduction-root /tmp/ahc023-independ-check
```

`reproduction-root` は封印したV3 runnerが作る `run/v3-authentic2000`、参照側の `run/v1-authentic2000` / `stage/ahc023-v1-authentic2000-final`、公開採点データの `run/auth-v1-official-metadata`、同一候補ソース・実行ファイルを含む実行ディレクトリ。全ケースの採点確定までは読み取りを拒否する。公式の原文どおりの整数計算とSQLite順位再集計。入力本文、出力本文、実行ファイル、他参加者の提出はこのディレクトリに載せない。 `VERIFIED.json` は別照合で得た集計のみ。
