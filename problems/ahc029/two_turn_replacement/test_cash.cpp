#define AHC029_UNIT
#include "reroll.cpp"
using namespace reroll;

Money cash_of(const vector<Project>& p,const Card& c,int target){
    Money paid=0;
    for(int j=0;j<int(p.size());++j)
        if((c.type==1||(c.type==0&&j==target))&&p[j].work<=c.work)paid+=p[j].value;
    return paid;
}

struct Reference {
    Money paid=0,best_known=0,total=0;
    int filled=0;
};

Reference brute(vector<Project> pr,vector<Card> hand,Choice a,Money unit,const Draws& draws){
    Reference out;
    const auto c=hand.at(a.card);
    vector<int> refill;
    for(int i=0;i<int(pr.size());++i){
        auto& z=pr.at(i);
        if(i!=a.project&&(c.type==0||c.type==2))continue;
        if(c.type==0||c.type==1){
            z.work-=c.work;
            if(z.work>0)continue;
            out.paid+=z.value;
        }else assert(c.type==2||c.type==3);
        z={INT64_MAX,0};
        refill.push_back(i);
    }
    out.filled=refill.size();
    hand[a.card]={0,unit,0};
    auto first=[&](const vector<Project>& p){
        Money v=0;
        for(const auto& q:hand){
            if(q.type==1){v=max(v,cash_of(p,q,0));continue;}
            if(q.type==0)for(int j=0;j<int(p.size());++j)
                v=max(v,cash_of(p,q,j));
        }
        return v;
    };
    out.best_known=first(pr);
    for(const auto& draw:draws){
        for(int t=0;t<int(refill.size());++t){
            auto [h,v]=draw[t];
            pr[refill[t]]={unit*h,unit*v};
        }
        out.total+=out.paid+first(pr);
    }
    return out;
}

int main(){
    const Bank draws=bank();
    mt19937 rng(29081029);
    uint64_t acts=0,play_cash=0,new_projects=0,empty=0,l20=0,cap_tests=0;
    for(int trial=0;trial<4400;++trial){
        Money u=1LL<<(rng()%21);
        vector<Card> h(2+rng()%6);
        vector<Project> p(2+rng()%7);
        for(auto& z:p){
            z.work=(1+rng()%256)*u-rng()%u;
            z.value=(1+rng()%1024)*u;
        }
        for(auto& c:h){
            c.type=rng()%5;
            c.work=c.type<2?max<Money>((1+rng()%50)*u/(1+rng()%4),1):0;
        }
        for(int i=0;i<int(h.size());++i)if(h[i].type!=4){
            const int times=(h[i].type==1||h[i].type==3?1:p.size());
            for(int j=0;j<times;++j){
                const Choice use{i,j};
                const auto& batch=draws[trial%BLOCKS];
                const auto a=evaluate(p,h,use,u,batch);
                const auto b=brute(p,h,use,u,batch);
                assert(a.paid==b.paid&&a.certain_next==b.best_known&&a.total==b.total&&a.filled==b.filled);
                ++acts;play_cash+=a.paid>0;new_projects+=a.filled;empty+=a.filled==0;l20+=u==(1LL<<20);
            }
        }
        Money capacity=0;
        for(int i=0;i<int(h.size());++i)if(h[i].type<2){
            capacity=max(capacity,h[i].work+u);
            for(int j=0;j<int(h.size());++j)if(j!=i&&h[j].type<2)
                capacity=max(capacity,h[i].work+h[j].work);
        }
        assert(capacity==capacity_two(h,u));++cap_tests;
    }
    {
        Policy p;p.level=1;p.p={{90,100},{210,130}};
        const vector<Card> h={{2,0,0},{0,45,0},{0,45,0}};
        Draws z;
        for(auto& s:z)for(auto& q:s)q={160,130};
        Counts d;
        const Choice old{0,0},work{1,0};
        assert(choose(p,h,old,work,z,90,1,d)==work&&d.veto==1);
        assert(evaluate(p.p,h,work,p.unit(),z).paid==0);
        assert(evaluate(p.p,h,work,p.unit(),z).certain_next==100);
    }
    {
        Policy p;p.level=1;p.p={{120,100},{210,130}};
        const vector<Card> h={{2,0,0},{0,10,0}};
        Draws z;
        for(auto& s:z)for(auto& q:s)q={4,6};
        const Choice work{1,0},cancel{0,0};
        Counts d;
        assert(choose(p,h,work,work,z,10,1,d)==work);
        assert(choose(p,h,work,work,z,10,2,d)==cancel&&d.pro==1);
        p.level=0;
        assert(choose(p,h,work,work,z,10,2,d)==work);
        p.level=1;
        assert(choose(p,h,work,work,z,1,2,d)==work);
    }
    cout<<"MATCH "<<acts<<" two_turn_actions "<<play_cash<<" immediate_payments "<<new_projects
        <<" replacement_draws_per_scenario "<<empty<<" no_replacements "<<l20<<" level20_actions "
        <<cap_tests<<" two_card_capacity\n";
}
