  // This set stores the same 64-bit surrogate state keys as unordered_set.
  // Iteration order is never read: accepted/expanded state order is unchanged.
  struct StampSet {
      vector<uint64_t> word;
      vector<unsigned> when;
      unsigned stamp=1;
      size_t count=0;
      explicit StampSet(size_t n=0){
         size_t p=bit_ceil(max(size_t(64),2*n));word.resize(p);when.resize(p);
      }
      void clear(){
         if(++stamp==0){fill(when.begin(),when.end(),0);stamp=1;}
         count=0;
      }
      bool insert(uint64_t id) {
         if(count*2>=when.size()){
            auto prev=move(word);auto prev_when=move(when);
            word.resize(prev.size()*2);when.assign(prev.size()*2,0);
            count=0;for(size_t i=0;i<prev.size();++i)if(prev_when[i]==stamp)insert(prev[i]);
         }
         size_t p=id&(when.size()-1);
         while(when[p]==stamp){if(word[p]==id)return false;p=(p+1)&(when.size()-1);}
         word[p]=id;when[p]=stamp;++count;return true;
      }
  };
