# 再現と一次記録

対象はステージを置いた時点の確定版ソース SHA-256 `f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d` と新規8種。公式ツール zip は [AtCoder配布物](https://img.atcoder.jp/ahc056/zUbWUSnS.zip)、SHA-256 `51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7`。公式genの復元と、公式vis及び独立採点をすべて実行するには、このフォルダを新たに取得して次を実行する。

```sh
sha256sum -c SHA256SUMS
bash reproduce.sh /absolute/path/to/official-gen /absolute/path/to/official-vis
```

同じ考察用種を生成し、入力のSHAと N,K,T,X の対応を照合する。GNU C++23でビルド（元と同じソース内 `#pragma GCC optimize("O3")`、CPU命令セット追加なし）。非常に長い固定試行も含む診断ドライバであり対話提出用ではない。生成コードの既定 main は正式基準のまま。各腕の実行順をケースごとにローテーション・反転したが、固定仕事の壁時間のみを記録し、同時間採否に用いない。再現コードは経過時刻ではなく出力ハッシュ・採点・経路で採否を照合。

- `evidence/input/`: 新規入力の種、歴史的な既出種の除外一覧、対応表、SHA。開発に使った8種を別実験で未使用とは呼ばない。
- `evidence/*.tsv.gz`: 独立再生/公式の一致、各ケースの C,Q、固定仕事の診断、実出力のハッシュ。
- `evidence/raw-outputs.tar.gz`: 新規8件の全184出力と診断stderr。これ自体は `python3 stage/verify.py .` で照合。
- `evidence/rigid.tsv`: 片軸の必要記号数の厳密な下限が得られた列。これは旧規則の発火単位と他方の軸を保つ条件に限る。
- `evidence/synthetic.txt`: 閉包・完全彩色・末尾最大化の試験。

正式2,000件をこのプログラムには渡していない。外部へのAtCoder提出はしていない。
