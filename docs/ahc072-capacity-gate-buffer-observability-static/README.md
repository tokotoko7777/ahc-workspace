# AHC072: 空床退避の過去ログでの観測可否（静的）

調整済みの開発ログだけを対象に、Gitのヘッダ17件と自作の記録処理・過去の説明を照合した。入力・手順・スコアのケース明細、保留、本番の原本、圧縮資料の中身は未閲覧。自然生成・採点・実行・時計なし。

## 保護版と強対照

[既存の正式比較](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc072-ordered-window-rejoin/README.md) の保護371位相当（既定1,450ms、622,464手、1,256,463,699,857点）と歴史上の同1,450ms旧混色（684,505手、1,131,760,843,880点）を分けた。候補・旧混色・共有足場の捕捉元のGit原バイトをSHA-256で再計算し、[凍結ハッシュ](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc072-ordered-window-rejoin/results/frozen.sha256) と一致。共有足場の捕捉元は保護版と同一バイト。

同じ1,450msでも [追加構築の強旧腕](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc072-ordered-window-rejoin/reproduce.sh) は別。発表当時の手順に固定したフラグを SOURCE_LOCK.tsv に保存した。旧混色を増量した腕だけに勝っても、新研究は採用しない。将来の主対照は改変なしの現371版、さらに同じ予算を現行の原始窓へ振る影を別に置く。今回その影の実体も測定もない。以前の保留は再試行しない。

## 旧の列を使えない理由

| 既存の開発台帳 | 記録されているもの | 今回の分子にできない理由 |
|---|---|---|
| ordered-window-rejoin の after-freeze-dev/interleaved-dev 等 | ケース・腕、最大高さ、跳躍数、効果、ハッシュ、旧近傍の集約 metrics | 高さ8に達した数でさえなく最大値。A/B同時の配置・荷の色/ID・実Bの元位置・空床経路・停止点がない |
| 同 park/inc と interleave/inc の metrics | 途中の別便塔をその場所に置き、距離3以上のジャンプに使った試行・成果。交互DPの停車点は既存の拾得と巣 | 空床に別便をどけて道を開ける処理とは逆。park の picked+背景≥8 を除く条件と距離≥3の使用必須から、固定人工の残し0・全て1辺の退避を観測できない |
| shared-relay の opportunity / terminal-relax / fixed / reference | 旧窓の左右・幾何数・より高い支持の効果・合法な組立・束のcap・出力ハッシュ。capacity_blocked_services は対象load＋足場高さ＋1が8超過した回数 | 現在の別便Bが道の栓であるかは測っていない。窓の端が記録されても全塔配置はなく、B前後の口や残るsuffixを判定できない |
| initial-tributaries / full-load-precheck | 一色の初期2枝、集合・荷サイズ・合流点・固定他塔の下での空床距離と作業量 | 別色の既積載塔を単独で除去した再距離と、別便の退避/復帰を測っていない |

[shared-relay](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc072-shared-relay/README.md) の調整済み固定10（自然6、長4）の旧出力原本は、記録上は保存され、出力SHAと元入力SHAの列もある。記録処理は塔の各状態をメモリ内で再生するが、出力するログは INFO/ARM/E/R と選択された旧足場の範囲。元入力の原バイトが同時に復元できることや、Library内の圧縮資料の追加列は未確認。したがって **今回の発生数は不明（ゼロではない）**。既存欄の重み付き合算やパラメータ調整では代替できない。

**次の作業枠（未実行）：** 上の既出開発10の元入力・旧stdoutがともにSHA一致で復元できるときだけ、旧ソルバを再起動せず逐語再生し、各ケースの「既積載の純8＋別色純5以上同時 → B除去時だけA路が開く → 空床q（最大4枠）の往復とAの非干渉が合法 → 同じ出口+後続を保ち強い旧分割より短い」を別々に数え、独立に短縮する盤が2件未満なら止める。

### 原本を開かない追加照合

同じGit固定版の shared-relay の `run/manifest.csv`（blob 504313aff576f90aae00f41d6eb0ba399d473bbc、記録SHA-256 80b60ed5bc15884b6a7a7dd643fccfa4588596491baac4b9c1f420ea480ee2bf）と `results/reference.csv`（blob f4c9098062fb2fd4392211eae964a928d2877b61、記録SHA-256 1a42831b949ca6469359e0118887263becf8668578c1e367b383bb171792de30）をメタデータとして突き合わせた。種・種別・名前・構造数値・入力SHAは10/10（通常6、長4）で一致、元入力SHAと旧stdout SHAは各10、種も10件で重複なし。作成側で期待されるパスだけ [台帳](DEV_REFERENCE_META.tsv) に併記。Git treeに乗る成果アーカイブの記録SHAは b54e5c08e2b9b2f4382cd85e88565241221bba847366af4e1dafdb2ad34aa018、byte数26,737。元入力/旧stdoutとも原バイトは未取得で、圧縮メンバーの収録や復元は未確認。したがって「確実なメタ10」「現物照合0」を混同しない。

次の発火の数え方と前後の塔/分割の保全は [観測ログ案](GATE_CENSUS_SCHEMA.md) に固定。実コホートはまだ一件も開いていない。
