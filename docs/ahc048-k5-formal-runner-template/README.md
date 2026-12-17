# K5正式の未実行ツールひな型

この組は承認後の正式実行のための静的な準備。照合元は [候補の事前登録](../ahc048-k5-formal-preregistration/)。BFS/bitsetは既存の独立検証器。本番もsoloもこのstage作成時点では実行しておらず、結果はない。Pythonの構文とBashの構文のみ確認。特に新候補ブランチへの切替、正式条件への変更、実提出・mainはしない。

追加広ゲートの親監査と正式開始の承認後にのみ、作業場へ src/ を stage/ として復元。別の新規soloを plan_k5_formal_solo_prepared.py で生成し、元の資産、追加ゲート・solo情報・当該コードを含むキットの実SHAを固める。未生成時に本番の結果や入力を試さない。run_k5_formal_prepared.sh は親承認後の引数と凍結manifestの両方が必要。結果が全件そろってから k5_formal_readback_prepared.py で2,000の生ファイルと歴史行を独立確認する。
