# 使い方: 作業フォルダを作る → 雛形を編集する → 1ファイルで提出

GitとGNU C++23対応の `g++` を使います。**Python 3.9以上が必要なのは、自動で提出用ファイルを作るときだけ**です。
コマンド例はBash用です。WindowsではWSL、または必要なツールにパスを通したGit Bashなどで実行してください。
Git BashだけではC++コンパイラは付属しません。Pythonのコマンド名が `python` の環境では `python3` を読み替えます。

普段編集するのは `problems/ahc004/main.cpp`。提出するのはそこから生成する `build/submit.cpp` です。
雛形を編集する前に一度動かしたいなら、[入力不要のサンプル](#編集せずに試す) に進んでください。
部品の選び方は [探索ガイド](SEARCH_GUIDE.md)、個々のAPIは [リファレンス](docs/LIBRARY_REFERENCE.md) です。

## コンテスト開始時の準備

コンテストごとに `AHCXXX` フォルダを作り、その中へリポジトリ全体を取得して始められます。
初めて取得するコマンドが **`git clone`**、取得済みのリポジトリを更新するコマンドが **`git pull`** です。
以下はAHC004の例です。`AHC004` と `problems/ahc004` の番号を参加する回に合わせて置き換えます。

### 新しく取得する場合

```sh
# AHC004フォルダの作成と、リポジトリ全体の取得をまとめて行う。
git clone https://github.com/tokotoko7777/ahc-workspace.git AHC004
cd AHC004

# まだproblems/にない回でも、このコマンドで作業フォルダを用意できる。
mkdir -p problems/ahc004 inputs outputs build
```

`AHC004/` 自体がリポジトリのルートになります。以降のコマンドはすべてここで実行します。
`library/`、`template/`、`scripts/` も一緒に取得されるので、別途コピーする必要はありません。

雛形のコピー・入力の用意・ビルド後は次の配置になります。

```text
AHC004/                        ← コマンドを実行する場所
├── library/                   ← 再利用するヘッダ
├── template/                  ← 手法別の雛形
│   ├── sa/                    ← 焼きなまし・山登り
│   ├── beam/                  ← ビームサーチ
│   ├── lns/                   ← 破壊・修復
│   └── rollout/               ← 先読み
├── scripts/bundle.py          ← 提出用の1ファイル化
├── problems/ahc004/main.cpp    ← 今回編集する解法
├── inputs/0000.txt             ← 公式のテスト入力
├── outputs/                   ← 手元で実行した結果
└── build/                     ← 実行ファイルと提出用submit.cpp
```

`inputs/`、`outputs/`、`build/` は既存の `.gitignore` の対象です。
公式ツールは `problems/ahc004/tools/` などへ置けます。
このあと [雛形を選び](#まず開くファイル)、[問題用のmain.cppへコピー](#問題ごとに書く部分) して実装します。

### 既に取得済みの場合

編集を始める前に、取得済みのフォルダで更新します。`cd` のパスは保存場所に合わせてください。

```sh
cd AHC004
git status
git pull --ff-only
mkdir -p problems/ahc004 inputs outputs build
```

手元に未保存の変更がある場合は、コミットやstashで保存してから更新します。
`--ff-only` は履歴が分岐している場合に停止するので、その場合は自分の変更との統合を別途行います。
自分の `problems/ahc004/main.cpp` がある場合は、次の雛形コピーを省略して続きから編集します。

Human Only向けに事前公開版の出典を残す場合は、開始前に
[公開したコミットIDを記録](docs/SOURCE_PROVENANCE.md#開始前に版を決める) しておきます。

```sh
# 公開済みの版を取得した後、大会開始前に一度記録する。
git rev-parse HEAD > build/source-ref.txt
```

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
問題固有の型・関数はTODO付きの宣言、探索ループは接続済みです。
**未編集の雛形は実行用サンプルではありません。TODOの型と関数を実装して使います。**

| 状況 | コピーするファイル |
|---|---|
| 完成解をコピーして全評価しながら焼きなまししたい | [sa/full-score.cpp](template/sa/full-score.cpp) |
| 差分評価で焼きなまし / 山登りしたい | [sa/delta.cpp](template/sa/delta.cpp) |
| 小さい状態でビームを組みたい | [simple.cpp](template/beam/simple.cpp) |
| 一部を壊して修復したい | [destroy-repair.cpp](template/lns/destroy-repair.cpp) |
| 状態コピー削減、巻き戻し、可変手数、行動列評価、先読み | [雛形一覧](template/README.md) |
| 実問題の入力から出力まで読みたい | [問題別の完成例](examples/search/README.md) |
| 編集せず小さなコードを動かしたい | [basic_usage.cpp](examples/basic_usage.cpp)（入力不要） |

## 問題ごとに書く部分

```sh
# main.cpp がない場合だけコピーする。ここでは全評価の焼きなまし。
if [ ! -e problems/ahc004/main.cpp ]; then
  cp template/sa/full-score.cpp problems/ahc004/main.cpp
fi
```

すでに `main.cpp` がある場合は上書きされません。例に使ったAHC004はすでに実装済みなので、コピーはスキップされます。
既存解を残して別の解を書きたい場合は新しい名前の `.cpp` を使い、ビルドと展開の入力パスもそのファイルに変更します。
コピーしたファイルで、次を実装します。既に自分の解法がある場合は、必要なincludeと呼び出しだけ取り込めます。

| 箇所 | 書く内容 |
|---|---|
| `Problem` のフィールドと入力 | 固定入力、距離表などの前計算 |
| `State` | 変化する解と、差分更新に必要なcache |
| 初期解 | 制約を満たし、時間切れでも出力できる完成解 |
| 評価 | 正式な得点の全再計算。高速化時の検算にも使う |
| 近傍 / 遷移 | 問題に合う変更、合法性判定、採用時の更新 |
| 出力・探索定数 | 解の出力形式、制限時間、温度、seed、ビーム幅など |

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

雛形のTODOを埋めたら、公式のテスト入力を例として `inputs/0000.txt` に置きます。
リポジトリのルート `AHC004/` で次を実行します。Pythonによる展開は不要です。

```sh
g++ -O2 -std=c++23 -Wall -Wextra -I . problems/ahc004/main.cpp -o build/solver
./build/solver < inputs/0000.txt > outputs/0000.txt
```

`-I .` は、`#include "library/xxx.hpp"` を探すときにカレントディレクトリ（リポジトリのルート）も使う指定です。
当日のコンテストで選ぶコンパイラ・規格に合わせてください。
対話問題は入力リダイレクトではなく、その問題のローカルテスタで実行します。
差分評価や巻き戻しを使う場合は [検算例](examples/debug/README.md) を参照してください。

## 提出用の1ファイルを作る

**おすすめは、提出前にPythonでまとめる方法です。** `main.cpp` から実際に参照しているローカルヘッダだけを再帰的に展開します。Pythonの追加パッケージは不要です。

```text
problems/ahc004/main.cpp + 参照しているローカルヘッダ
    ↓ python3 scripts/bundle.py
build/submit.cpp
```

たとえば `#include "library/timer.hpp"` の位置に、そのヘッダの本文を入れます。
そこからさらに別のローカルヘッダを読んでいれば、その参照も展開します。
`#include <chrono>` などの山括弧は残すので、提出先で利用できるヘッダを使ってください。
元のファイルには手を加えません。修正は `main.cpp` 側で行い、提出用ファイルを作り直します。

### 通常の結合

すべてのコマンドは `AHC004/` で実行します。`-o` の後ろが生成先です。

```sh
python3 scripts/bundle.py problems/ahc004/main.cpp -o build/submit.cpp
```

### 公開した版のURLを残す

事前公開コードの出典を残す場合は、**上のコマンドの代わりに**こちらを使います。
`build/source-ref.txt` には [開始前に記録したコミットID](docs/SOURCE_PROVENANCE.md#開始前に版を決める) が必要です。

```sh
python3 scripts/bundle.py problems/ahc004/main.cpp --source-ref "$(cat build/source-ref.txt)" -o build/submit.cpp
```

`--source-ref` は展開方法を変えるものではありません。展開した `library/` のヘッダが指定版と一致するか検査し、その版のURLをコメントで付けます。
雛形の `AHC_SOURCE` コメントはコピー元のURLに使うので残してください。
公開日時や規約への適合を確認する機能ではありません。参加回・部門の公式ルールに従ってください。
`differs from source-ref` が出たら、記録を更新して通すのではなく、[改行](#windowsの改行) やヘッダの差分を確認します。

### 展開後の確認

あえて `-I .` を付けずに、生成したC++ファイルだけをコンパイルします。

```sh
g++ -O2 -std=c++23 -Wall -Wextra build/submit.cpp -o build/submit_solver
./build/submit_solver < inputs/0000.txt > outputs/submit_0000.txt
```

公式テスタで合法性・得点を確認してから、**`build/submit.cpp`** を提出します。
時間制限で打ち切る探索は、コンパイル条件や実行時間によって出力が一致しないことがあります。
対話問題は生成した実行ファイルもローカルテスタ経由で確認してください。

<details>
<summary>手動で貼り付ける場合・展開コマンドの詳細</summary>

手動の場合は、元ソースを `build/submit.cpp` にコピーし、ローカルincludeをヘッダ本文で置き換えます。
依存するローカルヘッダも展開し、有効な条件分岐に配置して重複定義を避けます。
山括弧includeと出典コメントを残し、[LICENSE](LICENSE) の著作権・許諾表示を先頭のコメントに入れます。
出典の手動記載は [出典付き結合の手順](docs/SOURCE_PROVENANCE.md#手動で結合する場合) を参照してください。

- 追加のヘッダ置き場は `-I my_headers` で指定できます。探索順は「includeを書いたファイルのフォルダ → 指定した `-I` → リポジトリのルート」です。
- スクリプトは二重定義を防ぐガードとMIT表示を追加します。条件分岐への対応のため、出力テキストに同じ本文が複数回現れることはあります。
- 見つからない・循環するincludeはエラーです。マクロ展開・複数行のincludeや、同じヘッダを繰り返し評価するX-macro用途には対応しません。
- `-o` を省略すると標準出力へ書きます。入力ソースにリダイレクトすると上書きするので、上の例のように別ファイルを指定してください。

</details>

## 編集せずに試す

入力のいらない [完成サンプル](examples/basic_usage.cpp) で、通常ビルドと提出用の展開を試せます。
リポジトリのルートで実行します。`problems/` の既存ファイルは変更しません。

```sh
mkdir -p build
g++ -O2 -std=c++23 -I . examples/basic_usage.cpp -o build/basic_usage
./build/basic_usage
python3 scripts/bundle.py examples/basic_usage.cpp -o build/basic_submit.cpp
g++ -O2 -std=c++23 build/basic_submit.cpp -o build/basic_submit
./build/basic_submit
```

テスト入力は不要です。両方とも焼きなまし、行動列の再計算、長方形などのサンプル結果を表示します。

## ライブラリを探す・追加する

[APIリファレンス](docs/LIBRARY_REFERENCE.md) は目的別の索引から個々のヘッダへ進めます。
[探索ガイド](SEARCH_GUIDE.md) は手法の判断、[雛形一覧](template/README.md) はコードの接続を担当します。
新しい部品を追加する場合は、問題固有の処理を外へ出し、必要な契約と使用例を一緒に置きます。

結合スクリプトの検証:

```sh
python3 -m unittest discover -s tests -v
```
