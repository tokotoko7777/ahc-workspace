# 使い方

## コンテスト開始時の準備

初回だけリポジトリを取得します。すでに手元にあるなら、`library/` と `scripts/` が見えるフォルダを開くだけです。

```sh
git clone https://github.com/tokotoko7777/ahc-workspace.git
cd ahc-workspace
```

コマンド例はBash用です。WindowsではWSLや、`g++` とPythonが使えるGit Bashなどで実行します。
Python 3.9以上が必要なのは、提出用ファイルを作るときだけです。`python3` がない環境では `python` に読み替えてください。

## 問題ごとに書く部分

**リポジトリ直下の `main.cpp`** を普段の作業ファイルにします。`problems/` に置く必要はありません。
下は時計のヘッダを使う最小例です。すでに自分のコードがあれば、必要な `#include` を足すだけです。

```cpp
#include <iostream>
#include "library/timer.hpp"

int main() {
    Timer timer;
    std::cout << timer.elapsed_ms() << '\n';
}
```

[雛形](template/README.md) を使う場合は、選んだ1本を `main.cpp` にコピーしてTODOを埋めます。
手元の `main.cpp` を上書きしないようにしてください。雛形は未実装なので、そのままでは動きません。

## 提出用の1ファイルを作る

ルートで次のコマンドを実行します。

### コマンドで展開する（任意）

```sh
python3 scripts/bundle.py main.cpp -o submit.cpp
```

`#include "library/timer.hpp"` の位置にヘッダの中身が入り、その中のローカルincludeも順に展開されます。
**ヘッダ内の出典URLコメントもそのまま残ります。** `#include <iostream>` などは残ります。
`main.cpp` は変更されません。変更したら同じコマンドで `submit.cpp` を作り直します。

生成されたファイルだけでコンパイルできることを確認し、**`submit.cpp`** を提出します。

```sh
g++ -O2 -std=c++23 submit.cpp -o submit_solver
```

## 手元で実行する

普段は展開せず、`main.cpp` を直接コンパイルできます。

```sh
g++ -O2 -std=c++23 main.cpp -o solver
./solver
```

本番の解法は公式テスタで確認します。対話問題は直接実行ではなく対応するテスタを使います。

## 編集せずに試す

上の展開コマンドの `main.cpp` を `examples/basic_usage.cpp` に置き換えると、既存サンプルで試せます。入力は不要です。

## Windowsの改行

通常の展開ではコミットとの一致検査は行いません。版を固定するオプションでだけ、ヘッダの改行差が問題になる場合があります。
詳細は [出典付き結合の説明](docs/SOURCE_PROVENANCE.md) を参照してください。

## もう少し詳しく

- [部品一覧](docs/LIBRARY_REFERENCE.md)・[探索手法の選び方](SEARCH_GUIDE.md)
- [手動で貼り付ける方法と、必要になったときの版の固定](docs/SOURCE_PROVENANCE.md)
