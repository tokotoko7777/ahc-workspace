# 距離の合計と未到達数を、ラベル差分から更新

たとえば最短路木で閉鎖の先を一時的に未到達へ戻してから、通行可能な別経路で修復する場合。算術は望遠和なので更新途中に距離が何回変わっても、最後に配列を全走査した結果と同じ。配列やキャッシュ自体を所有しない。合計は未到達距離も含めた値で、未到達にペナルティを払う評価にも使える。

```cpp
ahc::DistanceLedger score{old_sum, 0, INF};
score.replace(dist[u], INF);
dist[u] = INF;
// Dijkstraの改善時:
score.replace(dist[u], improved);
dist[u] = improved;
if (score.all_reached()) next_total = score.sum;
```

AHC017ではソルバ内の同じ原理の更新を、通常の全再集計と111,068回照合。汎用版は別に180,000編集で愚直な合計・未到達数に一致した。本体にはまだ移さず、ライブラリへの足掛かりとして置く。
