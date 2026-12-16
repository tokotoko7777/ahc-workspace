# AHC017: 途中から正式監査を再開
 
別ディレクトリや別ホストでは、実際に採点した frozen.bin の SHA とケース出力の SHA を保ったまま再開する。再コンパイルが必要になってバイナリが異なる場合は旧結果に混ぜない（ツールチェーンが異なれば同ソースでもハッシュが異なる可能性があるため）。
 
1. 読み戻した正式シャードのアーカイブと、公式数値限定パックを用意する。公式数値限定パックには公式ツール、seed、順位・絶対得点表だけが入っており、他の参加者の解答や軌跡は一切入っていない。
2. そのZIPを新しい official-proof/verified-score-evidence.zip として置く。公式ツールの tools.zip と seeds はZIPから**その名前だけ**取り出し、固定SHAを確認してビルド・2,000入力生成。
3. audit_preflight.py でZIPから同じ公式証拠と全入力・ケース最小値の指紋を再生成。公式入力連結SHAは e6398933d84a0fab84310dde535f4083c1ff44ebd939a5620cebe15afbfaf410をピン留めする。
4. restore_checkpoint.py を新規ディレクトリに実行。凍結ソース/バイナリと既採点・解決のみの出力をSHA照合して再作成する。一部採点しか済んでいないときは順位を出さない。元の完全ローカル監査と同じ gate のチェックサムが一致していることを記録する。
 
    python3 formal/restore_checkpoint.py official-progress.tar.gz restored/
    python3 formal/audit_preflight.py official-proof/ original/ proof/
    python3 formal/solve_batch.py restored/frozen.bin original/ restored/solutions-new --cpu 0,1,2,3
    python3 formal/audit_cases.py vis independent original/ restored/solutions-new restored/scored-new --cpu 4,5,6,7,8 --independent-step 1

当時参加者を比較対象にするため read_pinned_candidate.py で所有者の旧snapshotを検証し、combine.py に旧と新の全行を渡す。最新の候補が新記録を作ったケースは、同じ新基準を旧・新・歴史上全参加者へ適用する。過去候補の読込元は以前保存済みの AHC017 guided-day-pricing の所有者成果パックで、他者のコードは不要。
 
途中の160件アーカイブを空ディレクトリへ復元し、実際には162件の二採点完了、90件の解のみ、凍結バイナリおよび採点ファイルのバイト一致を確認。引き続き500、1,000、1,500、2,000を段階保存。
