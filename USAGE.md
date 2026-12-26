# main.cpp を作って提出するまで

[部品の索引](library/README.md) · [探索の雛形](template/README.md) · [手元で実行](#手元で実行する) · [提出前の確認](#提出用の1ファイルを作る)

## そのまま貼る

作業場所はリポジトリ直下の `main.cpp` です。直接貼る場合、Python・コミット指定・追加の include パスは要りません。

| 今の状態 | 貼るもの | 貼る場所 |
|---|---|---|
| 既に解法がある | [部品の索引](library/README.md) から必要な `.hpp` | `main.cpp` の先頭に各 1 回 |
| ゼロから書く | [焼きなまし・ビームの枠](template/README.md) から `.cpp` を 1 本 | 空の `main.cpp` に全文。[問題部](#問題ごとに書く部分) を埋める |
| 手元で動かしてみる | [経路の完成例](examples/route/README.md) から `.cpp` を 1 本 | 空の `main.cpp` に全文。掲載の 5 点を入力する |

### 2 部品を一緒に使う

[timer.hpp](library/timer.hpp) と [lowlink.hpp](library/lowlink.hpp) の全文を順に貼り、下の例の **`#include <iostream>` から最後まで** を追加します。先頭 2 行のローカル include は、ヘッダを別ファイルで使うときだけ必要です。

```cpp
#include "library/timer.hpp"
#include "library/lowlink.hpp"
#include <iostream>

int main() {
  Timer timer;
  Lowlink g(3, {{0, 1}, {1, 2}});
  std::cout << g.is_articulation(1) << '\n';  // 1
  std::cerr << timer.elapsed_ms() << " ms\n";
}
```

3 頂点を一列につないでいます。中央の頂点 1 を除くと両端が分かれるため、標準出力は `1` です。計測値は標準エラーに出ます。
`using namespace ahc;` は不要で、以前の `ahc::Lowlink` も有効です。[自分の型名と重なったとき](library/README.md#名前が重なるとき)

## include を使う場合

リポジトリ直下なら上の例をそのままビルドできます。提出用の 1 ファイルにするには、最後に [手動で貼る](#手動で貼る) か、[任意のコマンド](#コマンドで展開する任意) で展開します。

## 問題ごとに書く部分

4 本の単体雛形は、冒頭の `Problem` の番号付き TODO を埋め、`#error` の 1 行を消します。`探索部` より下はそのまま使えます。

1. `read_input` に入力と前計算、`State` に探索中に変わる情報を書きます。
2. 焼きなましは `make_initial_state` に合法な完成解を用意します。ビームは構築の出発点を `make_initial_state` に、時間切れでも出せる完成解や手順を `make_fallback` に用意します。[定手数の木上版](template/README.md#木上版で予備解を省略する) では `make_fallback` を省略でき、完成解がない場合は途中の手順を出力できます。
3. 評価と近傍・遷移を実装します。ビームは[冒頭の `MAXIMIZE`](template/README.md#ビームの設定) が `true` なら最大化、`false` なら最小化です。距離や得点はそのまま返します。焼きなましの全評価版と差分版で最小化する場合は `-コスト` とします。
4. `print_answer` で解だけを標準出力へ書きます。`TIME_LIMIT_MS` は入力・初期化・出力に余裕がある値にします。

| 関数 | 返す値 |
|---|---|
| 全評価の `evaluate`、差分版の `full_score` | 完成解の絶対得点 |
| 差分版の `evaluate_move` | 新得点 − 旧得点。不合法なら `std::nullopt`。採用後に `apply_move` で更新 |
| ビームの `final_score` | 完成なら正式な得点、未完成なら `std::nullopt` |
| 基本ビームの `rank_score` | 途中の子を選抜する順位値 |
| 親 ID 版の `evaluate_action` | 途中なら `{順位値}`、完成なら `{0, 正式な得点}` |

ほかの 6 本は [ヘッダと組み合わせる雛形](template/README.md#ほかの雛形とライブラリ) です。例えば LNS の `repair` は修復後の絶対得点、修復できなければ `std::nullopt` を返します。

## コンテスト開始時の準備

手元でヘッダや雛形を使う場合は、`library/` と `scripts/` が見える場所を開きます。
初回は `git clone https://github.com/tokotoko7777/ahc-workspace.git` で取得できます。
次の手順は Bash 用です。コマンド展開を使う場合だけ Python 3.9 以上が必要です。

```sh
mkdir -p inputs outputs build
```

入力は `inputs/0000.txt`、実行結果は `outputs/`、ビルド成果物は `build/` に置けます。
公開版を固定した URL が必要なら [開始前の記録方法](docs/SOURCE_PROVENANCE.md#開始前に版を決める) を参照してください。

## 手元で実行する

問題に合わせて編集し、公式のテスト入力を `inputs/0000.txt` に用意します。
`main.cpp` のあるリポジトリ直下でコンパイルします。

```sh
g++ -O2 -std=gnu++23 -Wall -Wextra main.cpp -o build/solver
./build/solver < inputs/0000.txt > outputs/0000.txt
```

サブフォルダのソースが `#include "library/xxx.hpp"` を使う場合は、ルートで `-I .` を追加します。
元の `examples/search/*.cpp` は `../../library/` を使うものがあるので、別の深さへコピーした場合は
`library/` 形式へ直します。対話問題は、その問題のローカルテスタで確認します。

差分評価や巻き戻しを実装したら、[debugの完成例](examples/debug/README.md) のように全再計算と照合します。
入力・初期化時間も制限時間に含め、重い近傍・1層の展開・修復処理の内側でも必要に応じて時計を確認します。

## 提出用の1ファイルを作る

直接貼った場合は `main.cpp` 自体が提出用です。`#include "..."` が残っている場合のみ、以下のどちらかの方法で展開します。出典コメントと [MIT の著作権・許諾表示](LICENSE) を残し、提出するファイル単体で再ビルドします。

### 手動で貼る

1. include で書いた `main.cpp` を `submit.cpp` にコピーする。
2. `#include "library/xxx.hpp"` を、そのヘッダの全文へ置き換える。ローカルヘッダ内のローカルincludeも展開する。
3. 同じヘッダを二重に貼らない。標準の `#include <...>` は残す。
4. ヘッダ内の出典コメントを残し、[LICENSE](LICENSE) の著作権・許諾表示をコメントとして先頭に含める。
5. 以下の「展開後の確認」を行う。

このリポジトリのヘッダにはinclude guardがないものもあります。単純に同じ内容を二重に貼ると再定義になります。
条件付きincludeがある場合は、提出時に必要なヘッダが有効な位置に残るように整理してください。

### コマンドで展開する（任意）

[`scripts/bundle.py`](scripts/bundle.py) はPython標準ライブラリだけで動きます。追加インストールは不要です。

```sh
python3 scripts/bundle.py main.cpp -o submit.cpp
```

別のヘッダ置き場を使う場合は `-I` を追加できます。探索順は「include元のディレクトリ → 指定した `-I` → このリポジトリのルート」です。

```sh
python3 scripts/bundle.py main.cpp -I my_headers -o submit.cpp
```

- `#include "..."` を再帰展開し、`#include <...>` はそのまま残します。第三者ヘッダを山括弧で読み込む場合は、提出環境で提供されている必要があります。
- ヘッダごとのguardを付けるので、複数箇所から読んでも定義は一度だけ有効になります。条件分岐内での読み込みにも対応するため、出力テキストに同じヘッダ本文が複数回現れる場合があります。
- このリポジトリのMIT表示を先頭に追加します。元ソースとヘッダは変更しません。
- 存在しないinclude・循環includeはエラーにします。マクロによるinclude、複数行のinclude、X-macroなど同じファイルを繰り返し評価する用途には対応しません。
- `-o` を省略すると標準出力へ書きます。入力ファイル自身へのリダイレクトはせず、別ファイルを指定してください。`-o` では入力・依存ヘッダへの上書きを検出します。

### 公開した版のURLを残す（任意）

大会開始前に公開したコミットを記録済みなら、Gitも使って次のように結合できます。

```sh
python3 scripts/bundle.py main.cpp \
  --source-ref "$(cat build/source-ref.txt)" -o submit.cpp
```

各ヘッダとコピー元の雛形へ、そのコミットのURLを付けます。
ヘッダが指定版に存在しない・手元と内容が違う場合はエラーです。
公開日時を自動で保証するものではありません。
版の記録方法、`AHC_SOURCE` コメント、手動で出典を付ける方法は
[出典付きで提出用ファイルを作る](docs/SOURCE_PROVENANCE.md) にまとめています。

### 展開後の確認

```sh
# -I . を付けず、生成したファイルだけをコンパイルする。
g++ -O2 -std=gnu++23 -Wall -Wextra submit.cpp -o submit_solver
./submit_solver < inputs/0000.txt > outputs/submit_0000.txt
```

この `submit.cpp` を提出します。時間制限で終わる探索では反復数が変わるため、
ローカル版と出力が一致するとは限りません。合法性と得点をテスタで確認します。
生成後の修正は元の `main.cpp` に行い、再度展開します。

### Windowsの改行

[.gitattributes](.gitattributes) で `*.cpp` と `*.hpp` を `text eol=lf` に固定しています。
新規クローンでは `core.autocrlf=true` でもC++ファイルはLFでチェックアウトされ、
`--source-ref` のバイト単位の比較を通せます。

この設定を追加する前にクローンしたファイルや、エディタでCRLFに保存したファイルは、
CRLFのまま残る場合があります。次のコマンドで確認できます。

```sh
git ls-files --eol -- library template
```

`i/lf w/lf` が期待する状態です。`w/crlf` や `w/mixed` のファイルは、
エディタで改行をLFに変更して保存してください。コードの編集内容はそのまま残せます。
改行を直しても `differs from source-ref` が出る場合は、記録した版とのコード差分を確認します。

## ライブラリを探す・追加する

[全ヘッダの索引](library/README.md) · [API リファレンス](docs/LIBRARY_REFERENCE.md) · [読み物と検証記録](docs/README.md)

部品を追加するときは、ヘッダの出典・短い使用例と索引の 1 行を一緒に用意します。リポジトリ直下で次を実行すると、索引の漏れ、部品の共存、雛形や結合コマンドのテストを確認できます。

```sh
python3 -m unittest discover -s tests -v
```
