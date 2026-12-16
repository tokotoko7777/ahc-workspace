# AHC056: 満杯の状態列を除外する既存候補の独立確認

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)、公式生成器・採点器、既存自作コードのみ。より広い共同経路版は前ブロックで不採用。容量のみの chooseCap.cpp を、前の保留前から固定した同一ソースのまま、別の新規92入力で測定。他者のコード・提出・解説なし。Git操作・外部提出をしていない。

- [事前登録](PREDECLARED.md)と[結果](RESULT.md)
- [公式の比較根拠](OFFICIAL_EVIDENCE.md)
- source/chooseCap.cpp は SHA-256 f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d。
- 本番同一2,000の確認済み旧最良は47位相当、1,233,795,659,841点。首位saharan、1,899,994,171,242点。今回の局所C+Q比較は新しい公式順位の主張ではない。

## 再現

    bash test.sh
    mkdir -p build dev results
    for a in base more more255 chooseCap shadow; do g++ -std=gnu++23 source/$a.cpp -o build/$a; done
    python3 -B cases.py /path/to/gen /path/to/official-seeds.txt dev natural
    python3 -B cases.py /path/to/gen /path/to/official-seeds.txt dev long
    for g in natural long; do
      python3 -B run.py /path/to/vis dev/$g results/$g base=build/base more=build/more more255=build/more255 chooseCap=build/chooseCap shadow=build/shadow --cpu 3 --resume
    done
    python3 -B gate.py results
  
CPU番号は同一比較中に固定し、同等の空きコアを選べる。公式ツールは zUbWUSnS.zip、ハッシュは OFFICIAL_EVIDENCE.md と前ブロックに記載。読み戻した二つのアーカイブを同じ親に展開してから、以下で記録されたすべての入力・出力、公式・独立の採点、最短性、SHAをチェックできる。

    python3 -B verify.py . ../ahc056-capacity-confirmation-raw --official /path/to/vis

時刻制御で候補本数がわずかに変わることと、保存物のバイト同一性は別。以前の保留や真正入力の追加採点は行っていない。
