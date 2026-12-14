#define AHC023_GATE_TEST_ONLY
#include "gate-batch.cpp"
using namespace gate_lns;

int main(){
    const int root=0,t=10;
    const vector<int> parent{-1,0,1,1},ord{0,1,2,3};
    const vector<vector<int>> child{{1},{2,3},{},{}},adj{{1},{0,2,3},{1},{1}};
    {
        vector<Crop> c{{4,6},{1,6},{1,6},{1,4},{1,4},{5,8},{5,9}};
        vector<Task> init{{0,1,4},{1,2,1},{2,3,1}};
        Planner keep(root,t,c,parent,child,ord,init), clear=keep;
        assert(exact_valid(root,t,c,adj,init));
        assert(!keep.tryBatch(1,0,{3,2},false)&&keep.total()==15);
        assert(clear.tryBatch(1,0,{3,2},true)&&clear.diag.opened==4&&clear.total()==17);
        assert(exact_valid(root,t,c,adj,keep.tasks()));
        assert(exact_valid(root,t,c,adj,clear.tasks()));
    }
    {
        vector<Crop> c{{3,8},{1,9},{1,4},{5,10}};
        vector<Task> init{{0,1,3},{1,2,1}};
        Planner a(root,t,c,parent,child,ord,init);
        const auto old=a.owner;
        for(int i=0;i<4;++i){
            assert(!a.tryBatch(1,0,{2},i%2==0)&&a.total()==15&&a.owner==old);
            assert(exact_valid(root,t,c,adj,a.tasks()));
        }
    }
    cout<<"Set-release fixtures: common start 15, fixed ancestor 15, released ancestor 17; both rollback paths passed.\n";
}
