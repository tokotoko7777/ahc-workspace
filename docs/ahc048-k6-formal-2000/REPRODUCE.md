# 再現

~~~bash
g++ -std=c++23 src/k6_optin_single.cpp -o solver
./solver k6-portfolio 0 < input.txt > output.txt
~~~

C++単体の#pragma GCC optimizeが有効。タイマで結果が変動するので別実行のバイト一致は前提にしない。上の凍結ソースの既定は変更していない。実際に提出用に使う場合は下の別ファイル（差は引数なしの既定1行のみ）。この検証からはAtCoderへ提出していない。

~~~bash
g++ -std=c++23 delivery/submit.cpp -o submit_solver
./submit_solver < input.txt > output.txt
~~~

## 保存済みの結果を読む（再実行しない）

公式の絶対費用表 result.csv のSHAを照合して用いる。[旧正式](../ahc048-k5-formal-2000/)の旧A実コストはCSVの別列に凍結。Git版の明細だけでもA/Sの同じケースでの絶対値、全歴史参加者の共通case-min、相対順位、対象外全時計を再計算する。NumPyが必要。

~~~bash
sha256sum -c SHA256SUMS
ledger=$(mktemp -d)
cp -a results/. "$ledger/"
gzip -dc results/audit-cases.csv.gz > "$ledger/audit-cases.csv"
python3 src/readback.py /path/to/result.csv "$ledger"
~~~

生出力も確認する場合はRAW_ARCHIVE_SHA256.txtのハッシュでアーカイブを照合する。入力ハッシュのオプションには前回と同じ公式seed・公式genで復元した同順の2,000入力を指す。

~~~bash
here="$PWD"
tmp=$(mktemp -d)
tar -xzf /path/to/ahc048-k6-formal-raw.tar.gz -C "$tmp"
(cd "$tmp"; sha256sum -c "$here/results/raw-member-sha256.txt")
python3 src/readback.py /path/to/result.csv "$ledger" --raw "$tmp/run/formal-2000" --input-dir /path/to/verified/cases
~~~

元ランナーと公式基準のSHAはprotocol/内。正式の再実行は新しい作業場と固定機・元台帳・公式ツールを要求する。このページの再現は保存した結果を読み戻すだけで、ソルバ/採点器は動かさない。
