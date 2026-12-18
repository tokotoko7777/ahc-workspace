from pathlib import Path
import sys,hashlib
p=Path(sys.argv[1]);base=p.read_bytes()
assert hashlib.sha256(base).hexdigest()=="6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db"
s=base.decode()
def replace(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a))
    s=s.replace(a,b)
s='#define LATENT_PARTICLES 32\n#include <bit>\n#include <ctime>\n#include <cstdlib>\n#include <string_view>\n'+s
replace('using Clock = std::chrono::steady_clock;', '''struct Clock {
    using time_point=std::chrono::steady_clock::time_point;
    inline static int64_t ticks=0;
    static time_point now(){ticks+=89;return time_point(std::chrono::microseconds(ticks));}
};''')
replace('struct Model {','''static bool gradient_grouped045=false;
static bool gradient_audit045=false;
static bool gradient_profile045=false;
static int gradient_latent_call045=0;
struct Model {''')
a='''        if constexpr(D2_REUSE>0)if(part.size()>=4)cut_tape.push_back({used,part,answer});'''
replace(a,'''        if(gradient_audit045){
            std::cerr<<"GRAD_REPLY "<<used<<' '<<part.size();
            for(int v:part)std::cerr<<' '<<v;
            for(auto [u,v]:answer)std::cerr<<' '<<u<<' '<<v;
            std::cerr<<'\\n';
        }
'''+a)
a='''    const auto began=certified_mst::Clock::now();
    const int n=model.n;
    if(model.inequalities.empty())return;'''
replace(a,a+'''
    const int report_id=++gradient_latent_call045;
    const std::clock_t profiler=gradient_profile045?std::clock():0;
    uint64_t trajectory=0xcbf29ce484222325ULL;
    auto record_float=[&](float x){
        trajectory=(trajectory^std::bit_cast<uint32_t>(x))*0x100000001b3ULL;
    };''')
a='''    std::vector<F> slope_mem(ends.size());auto* slope=slope_mem.data();
    const int ne=int(ends.size()),nc=int(compare.size());
    const auto* er=ends.data();const auto* cp=compare.data();'''
replace(a,a+'''
    struct GradRow{int large,start,end;};
    std::vector<GradRow> compare_rows;
    std::vector<int> grouped_rhs;
    std::vector<float> sq_distance;
    std::vector<uint64_t> ready_distance;
    if(gradient_grouped045){
        compare_rows.reserve(std::min(ne,nc));
        grouped_rhs.reserve(nc);
        for(auto [large,small]:compare){
            if(compare_rows.empty()||compare_rows.back().large!=large)
                compare_rows.push_back({large,int(grouped_rhs.size()),int(grouped_rhs.size())});
            grouped_rhs.push_back(small);++compare_rows.back().end;
        }
        sq_distance.resize(ne);
        ready_distance.resize((ne+63)/64);
    }''')
a='''            for(int e=0;e<ne;++e){
                auto [a,b,_]=er[e];
                float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                float d=__builtin_sqrtf(dx*dx+dy*dy+1e-10f);
                dist[e]=d;slope[e]={dx/d,dy/d};
            }
            std::fill_n(delta,ne,0.0f);
            for(int j=0;j<nc;++j){int large=cp[j].first,small=cp[j].second;
                float z=dist[small]-dist[large];
                if(z>0){delta[small]+=z;delta[large]-=z;}
            }
            std::fill_n(force,n,F{});
            for(int e=0;e<int(ends.size());++e) {
                auto [a,b,_]=er[e];
                for(int k=0;k<2;++k){
                    const float f=delta[e]*slope[e][k];
                    force[a][k]+=f;force[b][k]-=f;
                }
            }'''
b='''            if(!gradient_grouped045){
'''+a+'''
            }else{
                std::fill_n(delta,ne,0.0f);
                std::fill_n(force,n,F{});
                std::fill(ready_distance.begin(),ready_distance.end(),uint64_t(0));
                for(int e=0;e<ne;++e){
                    auto [a,b,_]=er[e];
                    const float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                    sq_distance[e]=dx*dx+dy*dy+1e-10f;
                }
                const auto len=[&](int e){
                    const auto bit=uint64_t(1)<<(e&63);
                    auto& r=ready_distance[e>>6];
                    if(!(r&bit)){dist[e]=__builtin_sqrtf(sq_distance[e]);r|=bit;}
                    return dist[e];
                };
                const int* rhs=grouped_rhs.data();
                for(const auto& row:compare_rows){
                    const int u=row.large;
                    const float threshold=sq_distance[u];float z=delta[u],du=0.f;
                    for(int k=row.start;k<row.end;++k){
                        const int v=rhs[k];
                        if(sq_distance[v]<=threshold)continue;
                        if(du==0.f)du=len(u);
                        const float x=len(v)-du;
                        if(x>0.f){delta[v]+=x;z-=x;}
                    }
                    delta[u]=z;
                }
                for(size_t word=0;word<ready_distance.size();++word)
                    for(uint64_t mask=ready_distance[word];mask;mask&=mask-1){
                        const int e=64*word+std::countr_zero(mask);
                        const float de=delta[e];if(de==0.f)continue;
                        auto [a,b,_]=er[e];
                        for(int k=0;k<2;++k){
                            const float slope=(x[a][k]-x[b][k])/dist[e];
                            const float f=de*slope;
                            force[a][k]+=f;force[b][k]-=f;
                        }
                    }
            }
            if(gradient_audit045){
                for(int e=0;e<ne;++e)record_float(delta[e]);
                for(int i=0;i<n;++i)for(int k=0;k<2;++k){record_float(force[i][k]);record_float(x[i][k]);}
            }'''
replace(a,b)
a='''        if(frame<12)break;
        if(panel||final_particles){'''
replace(a,'''        if(gradient_audit045)for(int i=0;i<n;++i)for(int k=0;k<2;++k)record_float(x[i][k]);
'''+a)
a='''    if(!reps||panel)return;
    const float ratio=LATENT_BLEND/100.0f;'''
replace(a,'''    if(gradient_audit045||gradient_profile045)
        std::cerr<<"GRAD_WORK "<<report_id<<' '<<n<<' '<<ne<<' '<<nc<<' '<<reps<<' '<<steps<<' '
                 <<int(panel!=nullptr)<<' '<<trajectory<<'\\n';
    if(gradient_profile045)
        std::cerr<<"GRAD_CPU "<<report_id<<' '<<(std::clock()-profiler)<<' '<<CLOCKS_PER_SEC<<'\\n';
'''+a)
a='''int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);'''
replace(a,a+'''
    const auto mode=[](const char* key){
        const char* v=std::getenv(key);return v&&std::string_view(v)=="1";
    };
    gradient_grouped045=mode("AHC045_GROUPED_GRAD");
    gradient_audit045=mode("AHC045_GRAD_AUDIT");
    gradient_profile045=mode("AHC045_GRAD_PROFILE");''')
Path(sys.argv[2]).write_text(s)
