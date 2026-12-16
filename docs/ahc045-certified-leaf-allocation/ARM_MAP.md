# 実験腕の作り分け
各 CSV の binary SHA256 と、保存パック中の実バイナリを対応付ける。O3 はソース内。採点結果に限界時刻の揺れがあるため、ソースの同値性の主張と、CPU同一・出力のSHA一致を混同しない。

- old: src/incumbent.cpp。増量 more: src/match.cpp で SB_POLICY=0, SB_GROUP_TRIALS=60000, SB_GROUP_STALE=6500, GROUP_MS=730（全体1,710msは不変）。
- residual: src/match.cpp SB_POLICY=1、shadow: SB_POLICY=2。twostart: SB_POLICY=3（旧挙動を保った充填＋先に単独を取る充填）。
- region/region_shadow: SB_POLICY=0, SB_REGION=1/2。veto/conditional/cert_shadow: SB_POLICY=0, SB_CERT_CAND=1/2/3。
- late/late_shadow/late_greedy: SB_POLICY=0, SB_LATE=1/2/3, SB_LATE_PACK=1（初回は src/late_pair_triangle.inc の三角形実装）。
- tri-final / pack_final / pack_greedy / pack_shadow は実際の質問のパスを直接使う。SB_LATE_PACK=1 または3、SB_LATE_LEAVES=0、SB_LATE=1/3/2。
- leaf / leaf_greedy / leaf_shadow は SB_LATE_LEAVES=1, SB_LATE_PACK=3, SB_LATE_BIG=0, SB_REDIRECT=0、SB_LATE=1/3/2。
- terminal / terminal_shadow は src/terminal_before_big.cpp の SB_LATE=1/2。terminal_more は更に SB_TERMINAL_INIT_STALE=6500, SB_TERMINAL_INIT_TRIALS=60000, GROUP_MS=730。redirect/redirect_shadow/redirect_more は SB_REDIRECT=14、残りは対応腕と同じ。
- big_spare / big_shift / big_shift_shadow は src/terminal.cpp の SB_LATE_BIG=1、SB_REDIRECT=0/14/14、SB_LATE=1/1/2。大グループでは真のMSTを無理に求めず、現在の出力木の1本を非悪化で交換。通常サイズの再質問とは別。
- 早期開発版は実行ファイルとハッシュをrawに別保存。src/match.cpp は上から順に追加した最終研究用統合ソースなので、無効化してもコード配置まで古い実験と同じとは限らない。
