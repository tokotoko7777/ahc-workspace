#!/usr/bin/env python3
"""Optimize availability of either whole fallback path, instead of all edges of a single fallback."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'cache_only.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
a='std::pair<std::vector<int>,bool> archived_warm(Roads& r,SparseGroupConflicts& conflicts) {'
put(a,(p/'backup_portfolio.inc').read_text()+'\n'+a)
put('''    } else {
#ifndef AHC017_ENDPOINT_ONLY
        r.add_backups(conflicts);''','''    } else {
        if constexpr(AHC017_BACKUP)return {back17::run(r,conflicts,day,load,rng),true};
#ifndef AHC017_ENDPOINT_ONLY
        r.add_backups(conflicts);''')
put('''    std::uint64_t hash=1469598103934665603ULL;''','''    const auto& backup=back17::stats;
    std::cerr<<"backup_primary="<<backup.primary<<" backups_second="<<backup.alternates<<" backup_props="<<backup.proposed
             <<" backup_steps="<<backup.steps<<" proxy0="<<backup.value0<<" proxy1="<<backup.value1
             <<" backup_s="<<backup.wall<<" backup_owners="<<backup.updates<<' ';
    std::uint64_t hash=1469598103934665603ULL;''')
(p/'engine-backup-portfolio.cpp').write_text(s)
