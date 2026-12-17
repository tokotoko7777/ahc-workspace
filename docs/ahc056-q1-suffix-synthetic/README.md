# AHC056：Q=1 suffix端点の人工照合

[静的版](../ahc056-q1-suffix-static/README.md)の同じソース（manifest SHA 8bf438d96ed07b554e49226ab5214a652fc285ca1e61416c5589874ade57f398）を、単一のGNU C++23翻訳単位としてビルドして小合成だけ確認した。自然・既知24・公式gen/採点・タイム比較・本番・Gitは未実行。正式40位相当版は変更していない。

|検査|結果|
|---|---|
|3セルの短語全3,375組＋固定人工1,000組|生suffix array順・各セル境界LCP・同語/真prefixの最小色数が有限語を直接比較する参照と一致。構成の各局所語再生と停止契約も通過|
|独立2×2の5連結壁型、全始点、長さ0〜4の全5命令|15,620列すべてでC++の最小色数が非同型なイベント色分割の総当たりと一致。復元規則は全手、出発位置、命令、終端を独立な盤面再生で一致|
|壁方向・S・空|上の全列挙に明示的S 8,800列、空20列を含む。短語間の終端比較は各セル内だけ|
|4×4の単体入口|5手を保存して旧C+Q=4→端点3、同点再実行では旧stdoutを完全バイト保存。既存出力の上書きは拒否|
|取消|計数前は不明、厳密計数後かつ表の引渡し前の取消は厳密値だけを残し、未完のprogramを返さない|

生ログ：[CPP_AND_RETENTION.txt](results/CPP_AND_RETENTION.txt)、[INDEPENDENT_PARTITION.json](results/INDEPENDENT_PARTITION.json)。後者の参照は [前段の数学+人工再生](../ahc056-full-trace-recoding-design/README.md) に含まれるイベント色の分割器。suffix arrayやLCPを共用しない。長い固定仕事や実時間の見積りには使っていない。

再現は許可された人工枠のみ、静的版stageと前段の verify_synthetic.py を渡す：

    flock -n /workspace/shared/ahc-matched-benchmark.lock \
      taskset -c 8 bash verify_synthetic_all.sh <静的版stage> <前段verify_synthetic.py>

排他取得21:05:05.556 JST、返却21:05:13.829、実空き再確認21:05:21.446。これは資源の引継ぎ記録で、時限ベンチ計測ではない。

次は別許可後に、既知24を使うなら過去の合法な原本stdoutと入力SHAを固定した**研究用の計数のみ**。旧C+Qだけとの比較に加え、異なる命令数・セルごとに単項機械で必要な最少色数の最大値という安い必要下限と、正確な端点との差を分けることを提案。小さな所だけは有限suffixの直接参照を置き、軽量化が結果に影響しないことを確認。候補の出力・時計比較・本番・過去の採否の置き換えはまだしない。
