#ifndef AHC_PHASE_BOUNDARY_QUOTIENT_HPP
#define AHC_PHASE_BOUNDARY_QUOTIENT_HPP
// Source repository: https://github.com/tokotoko7777/ahc-workspace
// Proposed independent component; not part of the published library yet.
#include <algorithm>
#include <cassert>
#include <span>
#include <utility>
#include <vector>

namespace ahc {
class PhaseBoundaryQuotient {
public:
    using Graph=std::vector<std::vector<int>>;
private:
    const Graph* graph_;
    int source_;
    std::vector<unsigned char> base_;
    std::vector<int> ports_,port_id_,node_;
    std::vector<int> node_port_;
    Graph q_;

public:
    // The borrowed graph must remain alive and unchanged. Edges must be
    // undirected. A zero base_open entry is unavailable in every mode.
    // A port remains a distinct node and is open only when the mode says so.
    PhaseBoundaryQuotient(const Graph& graph,int source,
        std::span<const int> ports,std::span<const unsigned char> base_open)
        :graph_(&graph),source_(source),base_(base_open.begin(),base_open.end()),
         ports_(ports.begin(),ports.end()),port_id_(graph.size(),-1),node_(graph.size(),-1){
        const int n=graph.size();
        assert(n>0&&int(base_.size())==n&&source>=0&&source<n);
        for(int k=0;k<int(ports_.size());++k){
            int v=ports_[k];assert(v>=0&&v<n&&port_id_[v]<0);port_id_[v]=k;
        }
        int count=0;
        std::vector<int> queue(n);
        auto paint=[&](int u){
            if(!base_[u]||port_id_[u]>=0||node_[u]>=0)return;
            int tail=1;queue[0]=u;node_[u]=count;
            for(int i=0;i<tail;++i)for(int v:graph[queue[i]])
                if(base_[v]&&port_id_[v]<0&&node_[v]<0){
                    node_[v]=count;queue[tail++]=v;
                }
            ++count;
        };
        // Isolated exterior components without either a port or source may
        // be omitted. Their vertices still answer false to reach queries.
        paint(source);
        for(int u:ports_)if(base_[u])for(int v:graph[u])paint(v);
        node_port_.assign(count,-1);
        for(int u:ports_)if(base_[u]){
            node_[u]=node_port_.size();node_port_.push_back(port_id_[u]);
        }
        q_.resize(node_port_.size());
        for(int u:ports_)if(node_[u]>=0){
            for(int v:graph[u])if(node_[v]>=0){
                q_[node_[u]].push_back(node_[v]);
                q_[node_[v]].push_back(node_[u]);
            }
        }
        for(auto& x:q_){std::sort(x.begin(),x.end());x.erase(std::unique(x.begin(),x.end()),x.end());}
    }
    int quotient_vertices()const{return int(q_.size());}
    int original_vertices()const{return int(node_.size());}
    int ports()const{return int(ports_.size());}
    // Demands may change freely for an identical blocker state. A changed
    // exterior blocker must rebuild this view; it is not an edge deletion
    // on an already contracted component.
    bool matches_state(std::span<const unsigned char> open)const{
        return open.size()==base_.size()&&std::equal(base_.begin(),base_.end(),open.begin());
    }
    class Walk {
        friend class PhaseBoundaryQuotient;
        const PhaseBoundaryQuotient* q_;
        std::vector<unsigned char> seen_;
        explicit Walk(const PhaseBoundaryQuotient& q):q_(&q),seen_(q.q_.size()){}
    public:
        bool reachable(int v)const{
            assert(v>=0&&v<int(q_->node_.size()));
            const int x=q_->node_[v];return x>=0&&seen_[x];
        }
        // If the target is clear in the base state it can be visited as a leaf
        // through a reached adjacent cell. It is not added to the transit set.
        bool endpoint(int v) const{
            if(reachable(v))return true;
            if(!q_->base_[v])return false;
            for(int u:(*q_->graph_)[v])if(reachable(u))return true;
            return false;
        }
    };
    Walk flood(std::span<const unsigned char> permit) const{
        assert(permit.size()==ports_.size());
        Walk out(*this);
        auto pass=[&](int x){return node_port_[x]<0||permit[node_port_[x]];};
        int src=node_[source_];
        if(src<0||!pass(src))return out;
        std::vector<int> queue(q_.size());
        int count=1;queue[0]=src;out.seen_[src]=1;
        for(int i=0;i<count;++i)for(int x:q_[queue[i]])if(!out.seen_[x]&&pass(x)){
            out.seen_[x]=1;queue[count++]=x;
        }
        return out;
    }
};
}
#endif
