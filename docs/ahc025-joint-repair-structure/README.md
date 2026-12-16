# AHC025: 初期袋構築と質問の価値
AtCoder Heuristic Contest 025 終了済みの研究。10位相当の基準版は公式本番と同じ5,000入力で **484,175,230,450**、再集計した首位 **492,733,839,949**。Gitに存在する基準コードのSHA-256は04700d76…です。今スライスの採否は FORMAL_STATUS.txt、得点の出典は OFFICIAL_EVIDENCE.md。公式問題・ツール・順位数値と自作Gitだけを参照。他の参加者のコード、提出、解説は未使用。外部提出はありません。

初期構築、同じ候補を数多く試す対照、貸し借りの小近傍、符号が複数候補に役立つ質問、出力を保つ高速化を別に計測。短い説明と、効果が出なかった理由は STUDY.md。汎用部品と短い例は LIBRARY_PROPOSAL.md。候補を評価した条件は PROTOCOL.md と SPEED_GATE.md。正式基準のコードは parents/incumbent.cpp、各腕は source/。保存してあること自体は採用を意味しません。

## 小さい再現
公式ZIPのRustツールをreleaseでビルドして、同じ公式シード（除外確認用）を用意。GNU C++23で追加最適化フラグは不要。

    TOOL=/path/to/official/target/release
    ORIGINAL_SEEDS=/path/to/official/seeds.txt
    mkdir -p /tmp/ahc025-joint/bin
    g++ -std=gnu++23 parents/incumbent.cpp -o /tmp/ahc025-joint/bin/old
    g++ -std=gnu++23 source/match-pairs.cpp -o /tmp/ahc025-joint/bin/match-pairs
    python3 -B make_cohort.py "$TOOL/gen" "$ORIGINAL_SEEDS" /tmp/ahc025-joint/cases natural6 --exclude exclude_prior.txt
    cmp manifests/natural6.json /tmp/ahc025-joint/cases/natural6/manifest.json
    python3 -B run.py "$TOOL/tester" /tmp/ahc025-joint/cases/natural6 /tmp/ahc025-joint/result.csv incumbent=/tmp/ahc025-joint/bin/old match_pairs=/tmp/ahc025-joint/bin/match-pairs --cpu 3
    python3 -B paired.py --split /tmp/ahc025-joint/result.csv

内蔵最適化と実験源を展開するスクリプトは make.py。速度専用版は speed_clean.py、proof_speed_clean.py。返信バイトと独立整数採点は run.py、独立ライブ対話も調べる時は audit_live.py。bench.py は過去からの独立採点部品としてここではimportのみ。results/ は生の測定行（対話本体と入力は別パック）。タイマー型のCPUと微細な点差は当時の測定環境での値で、他のCPUで常に同じとは限りません。最高値一件除外の符号とケース別勝敗を確認してください。

    g++ -std=gnu++23 tests/small_assignment.cpp -o /tmp/ahc025-joint/test1
    g++ -std=gnu++23 tests/capacitated_batch.cpp -o /tmp/ahc025-joint/test2
    /tmp/ahc025-joint/test1 && /tmp/ahc025-joint/test2

本番の再現は、同じ計算・凍結・真正ゲートを満たした版だけ、formal_replay.py と formal_audit.py。本番の公式係数は告知訂正の10^8、半同順位を各ケースごとに整数丸め。旧候補と新候補を一人ずつ同じ1086名の大会へ加えて再集計するので、実際のAtCoderの個人順位ではありません。

別案の再現: 質問を変えずに既知符号表の探索だけ変える時は `python3 -B proof_speed_clean.py /tmp/book-flat.cpp 4`。旧辞書との全ルックアップ照合版には `--shadow`、順位インデックスとの組合せには `--rankfast`。Astra内部設計上の小規模テストは test_proof_index.py から生成できます。
D=2の符号差束方式は `python3 -B make.py /tmp/bag-diff.cpp --difference 2`。単に初期の質問配分を変えた比較版は `--difference 3`、順位比較の追加分を終盤に取っておく版は `--difference 4`。どの構成でも、異なる束の品を一回だけ足し合わせて真の比較を行い、片側を空にしません。
