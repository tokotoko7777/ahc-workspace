# AHC048 K5の厳密格子: 同じ配合だけを速く
 
[幾何の固定](../ahc048-k5-dual-geometry/)で使うK5全色整数格子。K4正式111には混ぜない。[下界の証明・範囲](PROOF.md)。凍結した同一配合計算をCPU6単独、共用排他で実行（17:24:39〜17:25:21 JST）。元開発3＋独立な新gen3は**速度の固定仕事の検算**で、同時間の解法採否セットではない。各例5腕×10回、全300回。同ケース内で各腕の順序は各位置2回ずつ。
 
|固定計算腕|壁中央値 ms|CPU中央値 ms|q38内側列挙の合計|
|---|---:|---:|---:|
|0 厳密素朴|524.640|519.159|63,960,000|
|1 外側不変の平面|87.355|87.357|10,267,488|
|2 外側選択も変更|37.120|37.096|4,403,423|
|3 q19上界を追加|21.622|21.627|1,557,865|
|4 q38の厳密区間も追加|14.163|14.143|109,626|
 
1回は1,000対象のq19→q38。最終腕は壁中央値約37.0倍、全6ケースで旧の中央値を下回った。新gen3の中央値527.429→14.980ms。全検体で腕4の最大24.656ms。4,680,000の外側ペアの下界評価はタイムに含む。内側回数の約583分の1は速度比ではない。端数配合後の描画、公式採点、旧整数探索を含めた全体速度は測っていない。外側ペア候補の色ごとの前計算Bankは1入力につき一度、測定外。
 
同じ6,000対象×2qで5腕全ての色重みと色誤差が完全一致。小240の内180と実192対象で全列挙、退化・同色・コプラナ・長細い配置・同点を含む。新しい腕4で元物理3件/q2の6出力もバイト一致、公式Rust/独立BFS/独立bitsetも同じ。K5/T境界の全体実力・正式は別の後段。
 
[事前条件](protocol/K5_PLANE_FIXED_BENCH_PROTOCOL.md)、[固定仕事全明細](results/work.csv)、[CPU/壁全明細](results/timed.csv)、[集計](results/summary.json)、[出力照合](results/matching-draw.json)。GNU C++23、ソース内O3。
 
~~~bash
g++ -std=c++23 src/k5_plane_bench.cpp -o k5_plane_bench
./k5_plane_bench validate inputs/old/in/*.txt inputs/fresh/in/*.txt >work.csv
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 ./k5_plane_bench bench 10 inputs/old/in/*.txt inputs/fresh/in/*.txt >timed.csv
~~~
 
描画照合は[幾何の再現](../ahc048-k5-dual-geometry/)の固定作業場で、 `src/make_k5_plane_draw.py` を使い `k5_dual_fixed.cpp` の五色評価関数だけを置換してからC++23ビルド。`src/check_k5_plane_draw.py bin/k5_plane_draw run/k5-dual-fixed-inputs run/k5-dual-fixed-drawn run/k5-plane-matching-draw` で公式＋独立＋元SHA確認。本番や他者コードは必要ない。
