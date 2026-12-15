import csv,statistics,collections,json,sys
data=collections.defaultdict(lambda:collections.defaultdict(list))
for row in csv.DictReader(open(sys.argv[1])):
    data[row['arm']][row['case']].append(row)
assert all(len(x)==24 for x in data.values())
switch={k:[r for e in sorted(v) for r in v[e][:1]] for k,v in data.items()}
base=switch['re-fixed-direct']
v0=dict(zip([r['case'] for r in base],[r['sha'] for r in base]))
for k,v in switch.items():
    assert dict(zip([r['case'] for r in v],[r['sha'] for r in v]))==v0
result={}
for k,r in switch.items():
    ans={f:sum(int(a[f])//int(a['repeats']) for a in r) for f in ('steps','skip','sync','board','joins')}
    assert ans['steps']+ans['skip']==272807 and ans['joins']==7745
    ans.update(cases=len(r),truth_all_sha_equal=True,
      summed_case_median_wall_ms=sum(statistics.median(float(a['ms'])/int(a['repeats']) for a in rs) for rs in data[k].values()))
    result[k]=ans
print(json.dumps(result,indent=2))
