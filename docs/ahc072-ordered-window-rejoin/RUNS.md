# 再実行メモ

正式と保留はREADMEの reproduce.sh。candidate.cpp を無条件で通常ビルドしたファイルが凍結候補。profile.json と routes/、incumbent.cpp、build.py から同じ候補を再生成できる（結果ハッシュ参照）。固定仕事は run_fixed.sh。実行前の空ディレクトリのみを使い、同ケースのCPUを揃える。

同じ開発セットの別腕を作るには、python3 build.py --experimental-defaults --out <新規.cpp> として生成し、全腕のBUDGET_MSを統一。原始窓の初版は PATCH_MODE=1、BFS共有は WINDOW_CACHE=1、段階合流は STAGE_MIX=1。強い追加同色対照は FRONT_REPEAT=1、他の改良はOFF。幅拡大は PATCH_MODE=2、逆探索は3/4、複数出口は5/6。高速化は PATCH_SPEED=15。既存のGNU C++23最適化pragmaを共通にした。

生成器から開発入力を作るには generate.py <公式バイナリのフォルダ> <本番シード> <出力先> <dev|pilot|follow|tune2|finaldev|construct>。シードとハッシュを seeds/ と比較。同一のケースの腕を paired.sh <vis> <入力群> <出力先> 'CPUの番号を空白区切り' <名前>=<バイナリ> ... で交代順に実行。結果は results/。過去のシステムseedを採否に使わない。

追加の独立した構造案と生成手順は [ALT_PARENTS.md](ALT_PARENTS.md)。凝った親の比較を再現する場合も、候補コードをその場で上書き・更新せず新しいファイルを作る。最終集計の読取検査は python3 check_outputs.py。
