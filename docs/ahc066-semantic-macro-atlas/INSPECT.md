# 確認した基準・関連枝

- main は [9fb8153](https://github.com/tokotoko7777/ahc-workspace/commit/9fb81532ac1f2092309b1e2887756e6c590c9c4d)。AHC066 の main の配置は [プレースホルダ](https://github.com/tokotoko7777/ahc-workspace/blob/main/problems/ahc066/.gitkeep)。対象ブランチは `codex/ahc066-geometric-macro-templates-20261121`、`codex/ahc066-joint-order-macros-20261121`、`codex/ahc066-macro-pose-routing-20261121`、`codex/ahc066-official-audit-20261121`。タイトル「AHC066」の関連PRを全状態で検索し、該当なし。
- [最良だった途中登録ソース](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc066-delayed-first-registration/candidate.cpp)（blob `56a0a18a52c1078af8f3e5335f32ffdbb3fc647a`）を `incumbent.cpp` にそのまま凍結。本番の同一2,000ケースで1,576,088,147,563点（298位相当）。同じ壁入力・840msの即登録対照は1,575,009,666,572点。
- 最初の[搬出順ビームの実験](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc066-delivery-order-beam/README.md)では多辞書を作ってビームごと増やす腕が不採用。そのままの再試行はせず、同一経路にだけ二辞書を当て直す安価な腕を別にした。
- 公式問題・質問・生成・採点・順位数値と利用者のリポジトリのみ。他者のコード、提出、解説、動画は未閲覧。今回Git書込・外部提出なし。
