# ビームを使うときに書き換える場所

**選んだ 1 本をリポジトリ直下の `main.cpp` に貼り、冒頭の設定と `struct Problem` だけを編集します。** `// ===== 探索部` から下と `main` はそのまま使えます。[まず動かす例](#同じ問題部を4種類で試す)は全種類に貼れます。

| どれを選ぶか | 状態の扱い | ③ で追加する処理 |
|---|---|---|
| [基本版](simple.cpp) | 子ごとに状態をコピー。小さい状態でまず試すとき | なし |
| [親 ID 版](action.cpp) | 親 ID と手で履歴を共有し、最後に手順を復元 | なし。`revert_move` があれば候補を調べるときのコピーを省ける |
| [木上版](tree.cpp) | 盤面 1 個を進めて戻す。大きな盤面と軽い差分更新に向く | `revert_move` |
| [可変手数の木上版](variable-cost-tree.cpp) | 1 手の長さが異なるとき、同じ消費ターンの候補を比較 | `revert_move` と `get_advance`。① に `max_generation` も追加 |

## コンテスト中の手順

先に `MAXIMIZE` を決めます。点を稼ぐなら `true`、手数や距離を減らすなら `false`。順位値と正式得点はどちらもこの向きで比較するので、符号を反転する必要はありません。`TIME_LIMIT_MS` と `BEAM_WIDTH` も冒頭で変更できます。

| TODO | 書く場所 | 最初に決めること |
|---|---|---|
| ① 入力と初期状態 | `read_input`、`State`、`Move`、`make_initial_state` | 固定入力は `Problem` に、手で変わる値は `State` に、1 手の指示は `Move` に入れる |
| ② 出力 | `print_answer` | 探索側が復元した `vector<Move>` を先頭から出す。行動数は `moves.size()`。予備解は省略可 |
| ③ 遷移 | `generate_moves`、`apply_move` | 合法手を列挙し、1 手分の変化を反映する。その枝を終えるときは空の配列を返す |
| ④ 選抜と提出 | `evaluate`、`final_score` | 次の層に残すための順位値と、今提出した場合の正式得点を別々に決める |
| ⑤ 重複排除 | `DEDUP`、`Key`、`make_key` | まず `false` のままで動かす。⑤ 全体を省略してもよい |

宣言だけの関数は末尾の `;` を本体に置き換え、`#error` の行を削除します。**手順の保存は全種類で探索側の仕事です。** `Move` は全版で、`State` は基本版と親 ID 版でコピーできる型にします。別の版に移るときは設定と問題部を移し、上の表にある追加処理だけを確認します。

## 目的に合わせて変える3か所

初期状態と選抜前の各候補について、`final_score` の値を比較します。`std::nullopt` は「今は提出できない」、`0` や負の値も「提出できる得点」です。**得点を保存したあとも手があれば探索を続けます。** 枝を止める条件は `generate_moves` に書きます。

| 目的 | `evaluate(s)` | `final_score(s)` | `generate_moves(s)` を空にする条件 |
|---|---|---|---|
| ゴールまでのターン数を最小化 | 残り距離 | 到達時だけ `s.turn` | 到達済み、または手数上限 |
| T ターン以内で得点を最大化 | 累積点や予測値 | 終了を選べる各時点の実得点 | `s.turn >= T` |
| ちょうど T ターンで得点を最大化 | 累積点や予測値 | `s.turn == T` のときだけ実得点 | `s.turn >= T` |

目標未達や採点前の状態では `std::nullopt` を返します。ビーム幅で候補を絞るため、最短や最高得点の保証はありません。最短到達でも、ゴールした枝だけが止まり、ほかの枝は探索を続けます。

## 同じ問題部を4種類で試す

位置 0 から毎ターン 1 または 2 マス進み、着地した位置の点を足します。位置 N で行き止まりです。入力の 1 行目は N と T、2 行目は位置 1〜N の点です。

`constexpr bool MAXIMIZE` の行から `// ===== 探索部` の**直前**までを次のコードで置き換えます。`MODE` はこの例の切り替え用です。

```cpp
enum class Mode { MinTurns, MaxByT, MaxAtT };
constexpr Mode MODE = Mode::MinTurns;  // この行を変える
constexpr bool MAXIMIZE = MODE != Mode::MinTurns;
constexpr bool PRINT_PARTIAL = true;

struct Problem {
    // ① 固定の得点表と現在の状態
    using Score = long long;
    int n, T;
    std::vector<Score> reward;
    struct State {
        int pos = 0, turn = 0;
        Score points = 0;
    };
    struct Move { int jump; };
    bool read_input() {
        if (!(std::cin >> n >> T) || n < 0 || T < 0) return false;
        reward.resize(std::size_t(n) + 1);
        for (int i = 1; i <= n; ++i)
            if (!(std::cin >> reward[i])) return false;
        return true;
    }
    State make_initial_state() const { return {}; }
    int max_generation() const { return MODE == Mode::MinTurns || T > n ? n : T; }

    // ② 各ターンの移動量を出す。0 手なら空行。
    void print_answer(const std::vector<Move>& moves) const {
        for (int i = 0; i < int(moves.size()); ++i)
            std::cout << (i ? " " : "") << moves[i].jump;
        std::cout << '\n';
    }

    // ③ 2 マス進んでも 1 ターン。最短到達では T を使わない。
    std::vector<Move> generate_moves(const State& s) const {
        if (s.pos == n || (MODE != Mode::MinTurns && s.turn >= T)) return {};
        std::vector<Move> moves{{1}};
        if (n - s.pos >= 2) moves.push_back({2});
        return moves;
    }
    int get_advance(const Move&) const { return 1; }
    void apply_move(State& s, Move& m) const {
        s.pos += m.jump;
        ++s.turn;
        s.points += reward[s.pos];
    }
    void revert_move(State& s, const Move& m) const {
        s.points -= reward[s.pos];  // 位置を戻す前に着地点の得点を引く
        --s.turn;
        s.pos -= m.jump;
    }

    // ④ 順位値と提出できる得点
    Score evaluate(const State& s) const {
        if (MODE == Mode::MinTurns) return n - s.pos;
        return s.points;
    }
    std::optional<Score> final_score(const State& s) const {
        if (MODE == Mode::MinTurns) {
            if (s.pos == n) return s.turn;
            return std::nullopt;
        }
        if (MODE == Mode::MaxAtT && s.turn != T) return std::nullopt;
        return s.points;  // MaxByT では 0 手も含めて比較
    }

    // ⑤ 同じターンの同じ位置なら今後の合法手と追加点が等しい。
    static constexpr bool DEDUP = true;
    using Key = int;
    Key make_key(const State& s) const { return s.pos; }
};
```

リポジトリ直下で次を実行します。`MODE` を変えたら再コンパイルします。

```sh
g++ -std=gnu++23 -O2 main.cpp -o solver
printf '6 4\n3 -6 8 4 -8 -9\n' | ./solver 10 64
```

| `MODE` | 出力例 | 得点の確認 |
|---|---|---|
| `Mode::MinTurns` | `2 2 2` | 3 ターンで位置 6 に到達 |
| `Mode::MaxByT` | `1 2 1` | 位置 1、3、4 で 3 + 8 + 4 = 15 点 |
| `Mode::MaxAtT` | `1 1 1 1` | 位置 1、2、3、4 で 3 − 6 + 8 + 4 = 9 点 |

`MaxByT` では 3 手目の 15 点を保存し、4 手目も試します。位置 4 からはどちらへ進んでも減点なので、保存した 3 手で終了できます。`MaxAtT` では 3 手の手順を提出できません。

## 盤面の持ち方と巻き戻し

例えばプレゼント配達で「ある山の上から k 個を隣へ移す」なら、[木上版](tree.cpp) に次のように書けます。

| 場所 | 持つもの・処理 |
|---|---|
| `Problem` | 盤面サイズ、各荷物の届け先、上下左右の移動量 |
| `State` | 各マスの山、マンハッタン距離の合計 `dist`、未配達数 `wrong`、手数 `turn` |
| `Move` | 出発マス、個数 k、方向、退避用の `old_dist` と `old_wrong` |
| `apply_move` | 現在の集計値を毎回退避。移す k 個だけ距離と配達判定の差を足し、山を移して `turn` を 1 増やす |
| `revert_move` | 移動先の上 k 個を元の山に戻し、退避した集計値を戻して `turn` を 1 減らす |
| `evaluate` と `final_score` | `MAXIMIZE = false`。順位値は `dist`、`wrong == 0` のときだけ正式得点に `turn` を返す |

山の配列に十分な容量を確保しておけば、移動と巻き戻しはそれぞれ O(k) です。まず 1 手を進めて戻し、山の順序・得点・手数が元通りか確認します。次に 2 手進めて逆順に戻すと、退避値を各手に持たせ忘れたミスも見つけられます。探索では同じ手を再適用するため、`Move` の行き先や個数は残しておきます。

<details>
<summary>③ の実装例を見る（山の順序を保って移す場合）</summary>

次のコードは `Problem` 内の型と遷移の部分です。各マスと荷物に通し番号を付け、`read_input` で `dist_to[荷物番号][マス番号]` にそのマスから届け先までの距離を入れておきます。山は `back()` が一番上です。`generate_moves` では隣接する異なる 2 マスと、元の山にある個数以下の正の k を選びます。

```cpp
using Score = long long;
std::vector<std::vector<int>> dist_to;
struct State {
    std::vector<std::vector<int>> pile;
    Score dist = 0;
    int wrong = 0, turn = 0;
};
struct Move {
    int from, to, k;  // 出力に使う指示。適用しても変えない
    Score old_dist = 0;
    int old_wrong = 0;
};
static void transfer(State& s, int from, int to, int k) {
    auto& a = s.pile[from];
    auto& b = s.pile[to];
    auto first = a.end() - k;
    b.insert(b.end(), first, a.end());
    a.erase(first, a.end());
}
void apply_move(State& s, Move& m) const {
    m.old_dist = s.dist;
    m.old_wrong = s.wrong;
    const auto& a = s.pile[m.from];
    for (auto it = a.end() - m.k; it != a.end(); ++it) {
        const auto& d = dist_to[*it];
        s.dist += d[m.to] - d[m.from];
        s.wrong += (d[m.to] != 0) - (d[m.from] != 0);
    }
    transfer(s, m.from, m.to, m.k);
    ++s.turn;
}
void revert_move(State& s, const Move& m) const {
    transfer(s, m.to, m.from, m.k);
    s.dist = m.old_dist;
    s.wrong = m.old_wrong;
    --s.turn;
}
```

`make_initial_state` で山を作るときに `dist` と `wrong` も初期化します。例えば下から `[0, 1, 2]` と積んだ山の上 2 個を `[3]` に移すと、`[0]` と `[3, 1, 2]` になります。宛先と出発地を入れ替えて同じ個数を移せば山が戻ります。

</details>


## 実行と提出

- **途中で打ち切る**　`./solver 0` で初期状態、`./solver 1 1` で 1 層・幅 1、`./solver 20 64` で最大 20 層・幅 64 を確認できます。第 1 引数が 0 以上のときは時計を使いません。提出時は引数なしで、入力前から `TIME_LIMIT_MS` を計ります。
- **予備解を省く**　`make_fallback` は書かずに始められます。提出できる解がなければ、最後に選抜を終えた層の首位を出します。0 層なら空手順です。未完成を許可しない場合は `PRINT_PARTIAL = false` で標準出力を空にして終了コード 1 を返せます。
- **予備解を用意する**　`std::pair<Score, std::vector<Move>> make_fallback() const` で正式得点と手順を返します。再生後の `final_score` が一致しない場合はエラーになります。[入力順に全点を回る例](../../examples/route/beam/action.cpp)も参照してください。
- **提出ファイルを作る**　基本版と親 ID 版はそのまま提出できます。木上 2 種は `#include "library/…hpp"` を該当ヘッダの全文に置換するか、`python3 scripts/bundle.py main.cpp -o submit.cpp` で展開します。[手順](../../USAGE.md#提出用の1ファイルを作る)

## 必要になったら変更するところ

- **重複排除**　同じ層で残りの合法手と追加点が同じで、順位の優劣が累積点と一致するときに `DEDUP = true` にします。残り資源なども区別する完全な `Key` を返します。独自型なら `==` と `std::hash` を用意します。[経路の例](../../examples/route/README.md)では訪問集合と末尾の点を組にしています。
- **可変手数**　`get_advance(m)` は適用前に決まる正の消費ターン数です。`max_generation()` は到着できるターンの上限です。`State` が持つターン数も同じ量だけ増減します。実行引数の層数は展開回数なので、問題のターン上限は問題部に書きます。[2 マス進むと 2 ターン使う例](../../docs/PATH_SEARCH.md#木上ビーム)
- **親 ID 版の高速化**　通常はコピーに `apply_move` を適用します。`revert_move` があれば親を進めて戻します。さらに子の情報を直接求められるなら、任意の `evaluate_move(s, m)` で子の `{順位値, 提出得点, 鍵}` を返せます。これが最優先です。`-DAHC_VERIFY` を付けると実際に遷移した結果と照合します。
- **以前の基本版・親 ID 版から移す**　`Action` を `Move` に、`generate_children` や `generate_actions` を `generate_moves` にそろえます。状態の更新は `apply_move` に、旧 `rank_score` や `evaluate_action` の選抜用の計算は `evaluate` に移します。`print_answer` には全版で手順が渡ります。直接呼ぶ場合も `auto result = beam_search(p);` の `result.answer` と `result.score` を読みます。途中解なら `result.score` は `std::nullopt` です。
