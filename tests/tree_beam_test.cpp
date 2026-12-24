// 同じ幅の愚直な層別ビームと、定手数・可変手数の両方を比較。
#include "../library/tree-beam-search.hpp"
#include "../library/cost-tree-beam-search.hpp"
#include <array>
#include <iostream>
#include <random>
#include <set>

struct CollisionKey {
    int pos;
    bool operator==(const CollisionKey&) const = default;
};
template<> struct std::hash<CollisionKey> {
    std::size_t operator()(CollisionKey) const { return 0; }  // 必ず衝突させる
};

namespace {
using namespace std;
struct Game {
    using Score = int;
    struct State {
        int t=0, pos=0, score=0;
        State()=default;
        State(State&&)=default;
        State(const State&)=delete;  // 親・子・最良解の保存中もコピーはできない
    };
    struct Move {
        int id, dt;
        int prev=0, reward=0;
    };
    int end, seed;
    bool variable;
    int balance=0;
    vector<Move> generate_moves(const State& s) const {
        vector<Move> out;
        if (s.t==end) return out;
        for (int i=0;i<4;++i) out.push_back({i,variable ? 1+(i+seed)%3 : 1});
        return out;
    }
    int get_advance(const Move& m) const {return m.dt;}
    void apply_move(State& s, Move& m) {
        m.prev=s.pos;
        m.reward=(s.pos+seed+m.id+s.t)%4-2;
        s.score+=m.reward;
        s.pos=(s.pos*2+m.id)%5;
        s.t+=m.dt;
        ++balance;
    }
    void revert_move(State& s, const Move& m) {
        s.pos=m.prev;
        s.score-=m.reward;
        s.t-=m.dt;
        --balance;
    }
    int evaluate(const State& s) const {return s.score+3*s.pos;}
    CollisionKey make_key(const State& s) const {return {s.pos};}
};

struct Ref {
    int t=0, pos=0, score=0;
    vector<int> path{};
    int rank() const { return score+3*pos; }
    void push(int i,int seed,bool varied) {
        score+=(pos+seed+i+t)%4-2;
        t+=varied ? (i+seed)%3+1 : 1;
        pos=(2*pos+i)%5;
        path.push_back(i);
    }
};

template<bool Varied, bool Keyed>
void compare(int width, int end, int seed, bool maximize) {
    Game p{end,seed,Varied};
    auto beam=[&] {
        if constexpr (Varied)
            return CostTreeBeamRunner<Game,CollisionKey>(p,{},0,width,end,maximize);
        else return TreeBeamRunner<Game>(p,{},0,width,maximize);
    }();
    vector<vector<Ref>> layers(end+1);
    layers[0].push_back(Ref{});
    int gen=0;
    auto validate=[&](const Game::State& s, const vector<Game::Move>& path) {
        Ref x;
        for (auto m:path) x.push(m.id,seed,Varied);
        assert(x.t==s.t && x.pos==s.pos && x.score==s.score);
        return x.path;
    };
    auto check_layer=[&] {
        if constexpr (Varied) {assert(beam.generation()==gen);}
        else {assert(beam.depth()==gen);}
        assert(beam.size()==int(layers[gen].size()));
        assert(beam.best_score()==layers[gen][0].rank());
        set<int> visited;
        beam.for_each_state([&](int r,const Game::State& s){
            assert(visited.insert(r).second);
            assert(validate(s,beam.restore(r))==layers[gen][r].path);
        });
        assert(int(visited.size())==beam.size() && p.balance==0);
    };
    for (;;) {
        check_layer();
        auto step=[&](auto watch,auto stop){
            if constexpr (Keyed) return beam.step_with_key_and_observe(watch,stop);
            else return beam.step_and_observe(watch,stop);
        };
        // 候補を 1 個見て中断。未確定の層を捨て、未来層と現在の親を保ったまま再開。
        if (gen<end) {
            int seen=0;
            auto interrupt=[&](int parent,const Game::Move& m,const Game::State& s,int,auto...){
                validate(s,beam.restore_candidate(parent,m));
                ++seen;
            };
            assert(!step(interrupt,[&]{return seen==1;}));
            assert(seen==1 && p.balance==0);
            check_layer();
        }
        int expected=0, observed=0;
        for (const auto& parent:layers[gen]) for (int i=0;i<4;++i) {
            Ref child=parent;
            child.push(i,seed,Varied);
            if (child.t>end) continue;
            layers[child.t].push_back(child);
            ++expected;
        }
        auto watch=[&](int parent,const Game::Move& m,const Game::State& s,int rank,auto... arrival) {
            assert(rank==s.score+3*s.pos && s.t<=end);
            if constexpr (Varied) assert(((arrival==s.t) && ...));
            auto recovered=validate(s,beam.restore_candidate(parent,m));
            assert(recovered.back()==m.id);
            recovered.pop_back();
            assert(recovered==layers[gen][parent].path);
            ++observed;
        };
        bool advanced=step(watch,[]{return false;});
        assert(observed==expected && p.balance==0);
        int next=gen+1;
        while (next<=end && layers[next].empty()) ++next;
        assert(advanced==(next<=end));
        if (!advanced) {check_layer();break;}
        gen=next;
        auto& all=layers[gen];
        stable_sort(all.begin(),all.end(),[&](const Ref& a,const Ref& b){
            return maximize ? a.rank()>b.rank() : a.rank()<b.rank();
        });
        vector<Ref> keep;
        set<int> pos;
        for (const auto& x:all) {
            if (Keyed && !pos.insert(x.pos).second) continue;
            keep.push_back(x);
            if (int(keep.size())==width) break;
        }
        all=keep;
    }
}

// 選抜で落ちる完成解も観測し、期限で層を破棄しても手順と得点が残る。
template<bool Varied>
void save_and_stop() {
    Game p{4,0,Varied};
    auto beam=[&] {
        if constexpr (Varied) return CostTreeBeamRunner<Game,CollisionKey>(p,{},0,1,4);
        else return TreeBeamRunner<Game>(p,{},0,1);
    }();
    int best=-100, seen=0;
    vector<Game::Move> answer;
    auto keep=[&](int rank,const Game::Move& m,const Game::State&,int,auto...) {
        ++seen;
        // ここではどの 1 手でも完成可能で、順位値とは別に小さい id を優先。
        if (-m.id>best) best=-m.id, answer=beam.restore_candidate(rank,m);
    };
    auto stop=[&]{return seen==2;};
    assert(!beam.step_and_observe(keep,stop));
    assert(p.balance==0 && seen==2 && best==0 && answer.size()==1 && answer[0].id==0);
    assert(beam.restore().empty());
    assert(beam.step_and_observe(keep));
    assert(beam.restore().front().id!=0 && answer.front().id==0 && p.balance==0);
}

void limits() {
    using Core=CostTreeBeamSearch<int,int,int>;
    Core b(0,0,5,6);
    auto apply=[](int& s,int a){s+=a;};
    auto undo=[](int& s,int a){s-=a;};
    auto score=[](int s){return s;};
    auto expand=[](int){return array{2,4,8};};
    assert(b.step(expand,apply,undo,score,score));
    assert(b.generation()==2);
    try {
        b.step([](int){return array{1,0};},apply,undo,score,score);
        assert(false);
    } catch (const invalid_argument&) {}
    assert(b.best_score()==2 && b.step(expand,apply,undo,score,score));
    assert(b.generation()==4 && b.best_score()==4);
    assert(b.restore()==vector<int>{4});  // 同点なら先に予約したもの
    assert(b.step(expand,apply,undo,score,score) && b.generation()==6);
    assert(!b.step(expand,apply,undo,score,score));
}

}  // namespace
int main() {
    for (int i=0;i<100;++i) {
        int w=1+(19*i)%9, t=i%12;
        compare<false,false>(w,t,i,i%2);
        compare<false,true>(w,t,i,i%2);
        compare<true,false>(w,t,i,i%2);
        compare<true,true>(w,t,i,i%2);
    }
    save_and_stop<false>();
    save_and_stop<true>();
    limits();
    std::cout<<"PASS 400 full beam traces (move-only states, collisions, interruption, retry)\n";
}
