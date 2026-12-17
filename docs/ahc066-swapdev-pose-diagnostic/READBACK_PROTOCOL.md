# AHC066：既出開発6件の原stdoutから固定置換だけを診断

対象は［凍結除外台帳の `SWAP_DEV_ONLY.csv`］に載る swap-window の既出6件。元は保存時点の298位相当ソルバの捕捉（ラベル `formalbest`）、**入力は真正本番・未使用ではない**。Gitの [保存箱](https://github.com/tokotoko7777/ahc-workspace/blob/b0f5eebb5d24ba9a0d919cad9127a089b804d6e1/docs/ahc066-swap-window/results/inputs-and-outputs.tar.gz) はSHA-256 `44b05f2a60ee649d362daac8f5196dadead8e46fb2657a236e2d2af48b2c3ef8`。入力SHAと捕捉stdoutの既存SHAが一致することを全12件で先に確認。

- 読むのは指定された `work/dev/in/0000..0005.txt` と `work/dev/0000..0005.formalbest.captured.out` だけ。保護したアーカイブからメモリ内で読む。置換版のコマンド本文を外へ書かず、rawアーカイブや元stdoutは保存時のバイトのまま。採点・実行体の再生成／起動・時計・経路変更は一切しない。
- 純リテラル単一登録で後から直接Pしたときだけ、登録と全Pの実際の開始・終了を再生から抽出。重複姿勢と回数を別にし、純Fの厳密証明または共同下界を先に適用。その後必要時のみ同期積BFS、同点順F/L/R。総50,000発見・50,000pop／ケース、反例追加6周上限。見つからないことを証明した場合と、上限で止まった場合は別記。
- 最初に条件を壊す実Pの印字キー、開始、要求終点、試行の終点を残す。F^qに短縮余地がないケースは最大前進距離を作った行、共同下界で閉じた場合はその行を一つ外したときの下界差を残す。下界の共同効果は単一Pのせいと断定しない。TからのA/E余裕と探索上限を別に示し、余裕E≤10は単なる診断ラベル。
- 固定置換が見つかった場合に限り、独立の座標解釈器で再生したS位置・球の順・把持・実P端点・登録端点・全搬出・A/Eが完全一致することを要求。旧との差は実コピー数で照合。これは元の実行痕跡に対する少数の研究値であり、成績・A/Bの採否ではない。

共同計算の排他下で次だけを実行する（親の指定CPU、実排他取得が必要）。 `qa_prefilter.py` は独立人工前段の既存ファイルの同一バイトを同梱。

~~~bash
sha256sum -c FROZEN_DIAGNOSTIC_SHA256SUMS
python3 -B diagnose_development.py /path/to/originals.tar.gz /path/to/SWAP_DEV_ONLY.csv > DIAGNOSTIC.json
~~~

