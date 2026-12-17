# 3D整数の厳密最近傍：Morton格子ライブラリ候補

[ヘッダ](library/morton-nearest-3d.hpp)・[使用例](examples/morton-nearest-3d-usage.cpp)・[独立総当り試験](tests/morton-nearest-3d-test.cpp)。**AHC048の105位相当の実装には未統合。公式・実入力の採点、速度計測、Git変更は行っていない。** 今回の結果は人工データの正しさのみ。

## 使い方

リポジトリ直下のcppに足す想定:

```cpp
#include "library/morton-nearest-3d.hpp"

using Index = ahc::MortonNearest3D<5,32,ahc::Morton3DChecked64>;
const std::array<Index::Entry,2> a{{{{-2,0,0},1}, {{2,0,0},9}}};
Index index;
if (index.rebuild(a) != ahc::Morton3DStatus::ok) { /* 旧状態を使う */ }
const auto q = index.nearest({0,0,0});
if (q.hit) {
  // q.hit->ordinal == 0, q.hit->d2 == 4
  // 自分の payloads[q.hit->ordinal] を使う。
}
```

点のIDは**入力spanの元添字**。Mortonソート後の位置や順位ではない。最小化は `(距離二乗, uint32_t rank, 入力元添字)`。rank省略は0、UINT32_MAXも有効。同座標・同順位の場合でも元添字の早いpayloadを返す。索引は必要な値を所有し、入力が消えても利用可。payload配列は呼出側。新しい点集合へ再構築する時も、中断／不正／割当失敗なら古い索引**と古いpayload**をセットのまま使う。raw配列を差し替える原子的処理であって、並行rebuildとqueryの同期は提供しない。

- **既定 `MortonNearest3D<>`**：座標int32全域。差をint64へ広げてから算出。各積はuint64、3項の和は66bit必要なのでGNUのunsigned `__int128`。int64座標は対象外。
- **`Morton3DChecked64`**：全入出力座標が `[-2^30,2^30-1]` の場合、距離は厳密なuint64。範囲外を丸めず `coordinate_out_of_range`。この既定外経路はsigned64を使わない。
- buildの成功は `ok`（空への正常rebuildもok）。検索の `empty` は空索引、`stopped` は非空の中断で、どちらもhit無し。検索の不正範囲も別。Stop callbackは `bool(ahc::Morton3DProgress) noexcept`。trueで停止、暫定解を公開しない。buildは成功時だけ一時バッファをswap。点数・確保サイズ・warmの元添字も境界検査。
- `GridBits` は各軸の格子幅1〜5bit、`TilePoints` は葉内の箱の最大点数1〜256、既定5bit／32点。格子は索引のためだけで、正確な距離・実点AABBで枝刈りする。作成 O(N+8^B)・記憶 O(N+8^B)。質問最悪は全点・全枝を見るため対数時間の保証はない。
- 無止め問い合わせは時計無し、枝や点の照会に動的確保無し。中断は部分結果再開ではない。ポーリングは論理操作と段境界で、単一のOS割当て／外部関数より短い時間内の停止は保証しない。

元のAHC048 q16では配合順位がそれぞれ一意なので、三番目の元添字は旧タイ判定と矛盾しない。ジェネリックのrank sidecar、全点境界スキャン、距離型、バッファ確保、warmの扱いで速度や中断箇所が変わり得る。**速いとはまだ言わない。** 次の性能対照では同じ固定点・クエリ、5bit/32点、元配合順・warm・整数域・同じ比較結果を先に確かめ、広幅加算とpayload配置の費用を分離する。問題固有の色・材料・配管・締切は含めていない。

## 実際に通した人工QA

GCCのGNU C++23とGNU C++17、両方で同じ独立総当り **50,029クエリ**（固定人工乱択5,160組は両距離型で比較）。箱の両端、同点の順位／元添字／payload、全同一点、タイル境界、負座標・範囲外を含む。Checked64の範囲外 **8** 拒否、build中断 **15**（全9段を含む）、query中断 **7**（全7段）、試験実行体だけでの `new[]` 失敗 **7**を照合。中断・確保失敗で前の索引からの正しいヒットを再確認。空と中断を取り違えず、割当サイズの整数ガードは無効spanを作らずヘルパーで検査。C++17は非所有viewの最小実装、C++20以上はstd::span。両規格の結果と短例出力はバイト一致。

短例は通常C++23/17・bundleでC++23の3つとも `preferred payload`。ローカルincludeパス無しの展開後ビルドとヘッダのURLコメントの保持を確認。標準ライブラリとGNUの整数演算以外の依存なし。正式版の点は確認し直していない。[全数値とSHA](audit.json)、[事前条件](FIXED_QA.md)、[静的設計の参照](../morton-nearest-3d-static-design/README.md)。

## 再現

候補stageのルートから。記録済みstdoutは [raw-v1](raw-v1)。作業排他の記録は計算占有の引き継ぎ時刻であり、性能データではない。

```sh
sha256sum -c PREFLIGHT.sha256
sha256sum -c SHA256SUMS
d=$(mktemp -d)
for std in 23 17; do
  g++ -std=gnu++$std -Wall -Wextra -Werror -I . tests/morton-nearest-3d-test.cpp -o "$d/test$std"
  "$d/test$std" | cmp - "raw-v1/test$std.stdout"
  g++ -std=gnu++$std -Wall -Wextra -Werror -I . examples/morton-nearest-3d-usage.cpp -o "$d/example$std"
  "$d/example$std" | cmp - "raw-v1/example$std.stdout"
done
```

普段はリポジトリ直下のcppから `python3 scripts/bundle.py main.cpp -o submit.cpp`。サブディレクトリの例ではルートのincludeを探すため `-I .` を指定。Git参照を利用者に要求しない。候補のヘッダ内URLは実在するリポジトリへの出典で、まだ存在しないファイルへのpermalinkを装わない。

