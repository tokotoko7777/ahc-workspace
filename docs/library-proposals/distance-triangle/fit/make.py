from pathlib import Path
import hashlib,sys
b=Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(b).hexdigest()=="737559dafa8ea26a8a1025b271853372feb676b58b8cbb81fcdb08b33b12635d"
s=b.decode()
def rep(a,b):
    global s
    assert s.count(a)==1
    s=s.replace(a,b)
rep('#define LATENT_PARTICLES 32\n#include <bit>','#define LATENT_PARTICLES 32\n#include <bit>\n#include "euclidean_triangle_f32.hpp"\n#include <span>')
rep('static bool gradient_grouped045=false;','''static bool gradient_grouped045=false;
static int dense_mode045=0;
static double dense_cpu045=0.0;''')
rep('    int reps=0,steps=0;','''    int reps=0,steps=0;
    ahc_triangle_f32::Workspace dense_scratch;
    std::array<ahc_triangle_f32::Point,800> dense_pts;''')
rep('''        if constexpr(LATENT_FULL) if(!panel){
            for(int key:pairs){
                int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                expect[key]+=__builtin_sqrtf(dx*dx+dy*dy);
            }
        }''','''        if constexpr(LATENT_FULL) if(!panel){
            const auto dense_start=gradient_profile045?std::clock():0;
            if(dense_mode045==0){
                for(int key:pairs){
                    int a=key/n,b=key%n;float dx=x[a][0]-x[b][0],dy=x[a][1]-x[b][1];
                    expect[key]+=__builtin_sqrtf(dx*dx+dy*dy);
                }
            }else if(dense_mode045==1){
                for(int i=0;i+1<n;++i)for(int j=i+1;j<n;++j){
                    float dx=x[i][0]-x[j][0],dy=x[i][1]-x[j][1];
                    expect[i*n+j]+=__builtin_sqrtf(dx*dx+dy*dy);
                }
            }else{
                for(int i=0;i<n;++i)dense_pts[i]={x[i][0],x[i][1]};
                dense_scratch.add_fast(std::span{dense_pts.data(),std::size_t(n)},std::size_t(n),expect_mem);
            }
            if(gradient_profile045)dense_cpu045+=double(std::clock()-dense_start)/CLOCKS_PER_SEC;
        }''')
Path('source.cpp').write_text(s)
