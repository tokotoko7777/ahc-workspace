# AHC062 本番同条件での比較可否

[公式問題・採点](https://atcoder.jp/contests/ahc062/tasks/ahc062_a)。200×200を縦・横・斜めの隣接だけで重複なく訪問し、ケースの重み付き総和を40,000で割って最も近い整数に丸める。正整数であれば (V+20,000)//40,000。100ケースの和を最大化、相対分母はない。3秒・1,024 MiB。終了後のシステムテストなし。

- [公式結果](https://atcoder.jp/contests/ahc062/results/json) で首位は **gazelle**。順位は取得できるが得点のフィールドはない。
- [公式順位表](https://atcoder.jp/contests/ahc062/standings)、[順位JSON](https://atcoder.jp/contests/ahc062/standings/json)、[gazelleの採点一覧](https://atcoder.jp/contests/ahc062/submissions?f.User=gazelle&f.Status=AC) は公開取得でログインへ遷移した。個別提出やコードは閲覧していない。
- [入力対応CSVの候補URL](https://img.atcoder.jp/ahc_standings/ahc062/input.csv)・[得点CSVの候補URL](https://img.atcoder.jp/ahc_standings/ahc062/result.csv)・[シード候補URL](https://img.atcoder.jp/ahc062/seeds.txt) はHTTP 403。公式ツール同梱の50件（0～49）が、本番100件とどのように対応するか確認できない。
- したがって **本番1位超えは未判定**。公開0～49や同じ生成器で作った新規ケースは回帰・研究用で、順位比較には使わない。公式採点と同じ100入力および得点を得た場合のみ凍結コードを両者同条件で確認する。入力を重みの昇順にできたと仮定したケース上界は533,333,333だが、その順に隣接できるとは限らない。

| ファイル | SHA-256 |
| --- | --- |
| [公式ツールZIP](https://img.atcoder.jp/ahc062/u5OpcTjC.zip) | 81619ab6bceca755711bb045ab24701507f6d3f264a0ed4fd67b8def95da626d |
| tools/src/lib.rs | ae08809da1eb73459f6aed32520fdfd3a93628adc9bb9a2e9b71f62188a647c9 |
| tools/seeds.txt（50配布） | 5f01dd57fd3b4044fac93aaac2589bf49e34cbe1dc0713254c0f339ba2123bce |

着手時の[main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc062)は空の雛形。関連は[重み付き区間反転](https://github.com/tokotoko7777/ahc-workspace/tree/81151ac7b6335424f69b3bbb9da842061e296fb8)と[2レーン](https://github.com/tokotoko7777/ahc-workspace/tree/083860ab332b39fa278b1736e3ca1e0561dc6765)。後者の2レーン＋280,000提案を現行基準にした。旧実験で端点回転は未使用18件の合計を279,126点悪化し不採用。今回の2区間交換は端点回転とは違い、端点回転は既定で試さない。関連PRは該当なし。公式と自作の記録だけを使用。
