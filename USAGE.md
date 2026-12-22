# main.cpp に部品を入れる

## そのまま貼る

**探索から始める場合**は [焼きなまし・ビームの 4 本](template/README.md) から 1 本の全文を、直下の空の `main.cpp` に貼ります。
出典 URL と標準ヘッダを残し、冒頭の `Problem` の番号付き TODO を実装して `#error` を消します。試すだけなら [経路問題の完成例と入力](examples/route/README.md) を使います。

[部品と短い例](library/README.md) から使う `.hpp` を開き、**全文をリポジトリ直下の `main.cpp` の先頭**に貼ります。
標準ヘッダと出典 URL を残します。複数の部品を使う場合も各 1 回だけ貼ります。
貼った後は `Lowlink g(n, edges);`、`Timer timer;` のように直接書けます。以前の `ahc::Lowlink` も有効です。[名前が重なるとき](library/README.md#名前が重なるとき)
これで 1 ファイルとして使えます。Python もコミット指定も不要です。

## include を使う場合

```cpp
#include <iostream>
#include "library/lowlink.hpp"

int main() {
  Lowlink g(3, {{0, 1}, {1, 2}});
  std::cout << g.is_articulation(1) << '\n';  // 1
}
```

この `main.cpp` はルートで直接コンパイルできます。1 ファイルにするには、引用符付き include をヘッダの全文に置き換えるか、
`python3 scripts/bundle.py main.cpp -o submit.cpp` で展開します。[展開オプション](#コマンドで展開する任意)

## コンテスト開始時の準備

手元でヘッダや雛形を使う場合は、`library/` と `scripts/` が見える場所を開きます。
初回は `git clone https://github.com/tokotoko7777/ahc-workspace.git` で取得できます。
以下は Bash 用の例です。コマンド展開を使う場合だけ Python 3.9 以上が必要です。

```sh
mkdir -p inputs outputs build
```

入力は `inputs/0000.txt`、実行結果は `outputs/`、ビルド成果物は `build/` に置けます。
公開版を固定した URL が必要なら [開始前の記録方法](docs/SOURCE_PROVENANCE.md#開始前に版を決める) を参照してください。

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

## まず開くファイル

[手法別の雛形](template/README.md) から、解の作り方に合うファイルを選びます。
完成解をコピーして改善するなら [全評価型の焼きなまし](template/sa/full-score.cpp)、
候補を残しながら構築するなら [状態コピー型のビーム](template/beam/simple.cpp) から始められます。
下表の最初の 4 本は問題部を埋めると単体で実行できます。ほかの雛形は `library/` と組み合わせ、TODO を実装します。

| 状況 | コピーするファイル |
|---|---|
| 完成解をコピーして全評価しながら焼きなまししたい | [sa/full-score.cpp](template/sa/full-score.cpp) |
| 差分評価で焼きなまし / 山登りしたい | [sa/delta.cpp](template/sa/delta.cpp) |
| 小さい状態でビームを組みたい | [simple.cpp](template/beam/simple.cpp) |
| 選抜後だけコピーし、親 ID で復元したい | [action.cpp](template/beam/action.cpp) |
| 一部を壊して修復したい | [destroy-repair.cpp](template/lns/destroy-repair.cpp) |
| 巻き戻し、可変手数、行動列評価、先読み | [雛形一覧](template/README.md) |
| 実問題の入力から出力まで読みたい | [問題別の完成例](examples/search/README.md) |
| 編集せず小さなコードを動かしたい | [basic_usage.cpp](examples/basic_usage.cpp)（入力不要） |

## 問題ごとに書く部分

手動で貼る代わりに、次のようにコピーもできます。

```sh
# 使いたい手法の雛形を選ぶ。ここでは全評価の焼きなまし。
test -e main.cpp || cp template/sa/full-score.cpp main.cpp
```

コピーしたファイルで、次を実装します。既に自分の解法がある場合は、必要なincludeと呼び出しだけ取り込めます。

| 箇所 | 書く内容 |
|---|---|
| `Problem` のフィールドと入力 | 固定入力、距離表などの前計算 |
| `State` | 変化する解と、差分更新に必要なcache |
| 初期解 | 焼きなましは合法な完成解。ビームは構築の出発点と、時間切れでも出せる完成解 |
| 評価 | 正式な得点の全再計算。高速化時の検算にも使う |
| 近傍 / 遷移 | 問題に合う変更、合法性判定、採用時の更新 |
| 出力・探索定数 | 解の出力形式、制限時間、seed、ビーム幅など。焼きなましの温度は既定で自動 |

評価の戻り値は手法によって異なります。ここを合わせてから差分化します。

| 接続先 | 渡す値 / 返す値 | 状態の変更 |
|---|---|---|
| `sa/full-score.cpp` の `evaluate` | 完成解の絶対スコア | 変更しない |
| SAの `accept` / Runnerの `evaluate_move` | **改善量**。最大化: 新−旧、最小化: 旧−新 | 評価中は変更しない。採用時だけ反映 |
| LNSの `repair` | 修復後の**絶対スコア**。失敗は `nullopt` | 候補だけを修復する |
| ビームの評価 | 子状態の**順位値そのもの** | Action型は評価中に変更しない。Tree型はapply / revert |
| Rolloutの `evaluate_action` | その手を選んだ後の仮実行結果の評価値 | 実状態は変更しない |

雛形の局所探索は最大化を基本にしています。距離最小化なら、絶対スコアを `-distance` に揃えると使いやすくなります。
ビームの途中順位値と正式な最終得点は分けて管理します。

## 手元で実行する

問題に合わせて編集し、公式のテスト入力を `inputs/0000.txt` に用意します。
`main.cpp` のあるリポジトリ直下でコンパイルします。

```sh
g++ -O2 -std=gnu++23 -Wall -Wextra main.cpp -o build/solver
./build/solver < inputs/0000.txt > outputs/0000.txt
```

`#include "library/xxx.hpp"` はコピー先に依存せず、`-I .` で見つかります。
元の `examples/search/*.cpp` は `../../library/` を使うものがあるので、別の深さへコピーした場合は
`library/` 形式へ直します。対話問題は、その問題のローカルテスタで確認します。

差分評価や巻き戻しを実装したら、[debugの完成例](examples/debug/README.md) のように全再計算と照合します。
入力・初期化時間も制限時間に含め、重い近傍・1層の展開・修復処理の内側でも必要に応じて時計を確認します。

## 提出用の1ファイルを作る

AHCに提出するのは、ローカルヘッダに依存しない **1つのC++ファイル** です。
手動で貼る方法とコマンドで展開する方法のどちらでも構いません。

### 手動で貼る

1. 貼り付け済みの `main.cpp` はそのまま使えます。include で書いた場合は、別の `submit.cpp` にコピーして以下を行います。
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

## ライブラリを探す・追加する

[APIリファレンス](docs/LIBRARY_REFERENCE.md) は目的別の索引から個々のヘッダへ進めます。
[探索ガイド](SEARCH_GUIDE.md) は手法の判断、[雛形一覧](template/README.md) はコードの接続を担当します。
新しい部品を追加する場合は、問題固有の処理を外へ出し、必要な契約と使用例を一緒に置きます。

結合スクリプトの検証:

```sh
python3 -m unittest discover -s tests -v
```
