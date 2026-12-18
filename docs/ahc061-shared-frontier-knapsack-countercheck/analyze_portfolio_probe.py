import csv,collections,json,statistics,math
T=collections.defaultdict(list)
for row in csv.DictReader(open('portfolio-probe.csv')):
    t=tuple(row[k]for k in ['source','file','M','U','t','mode','bank'])
    T[t].append(row)
R=[]
for key,rows in sorted(T.items()):
    assert len(rows)==32
    a=rows[0]
    g=dict(zip(['source','file','M','U','t','mode','bank'],key))
    d={}
    for H in ('near','far'):
        for x,y in (('first','old'),('first','extra'),('plan','old'),('plan','extra'),('plan','first')):
            z=[float(v[x+'_'+H])-float(v[y+'_'+H])for v in rows]
            d[x+'-'+y+'_'+H]={'mean':statistics.mean(z),'se':statistics.stdev(z)/math.sqrt(len(z)),
                             'worlds_positive':sum(d>0 for d in z),'worlds_negative':sum(d<0 for d in z)}
    d['equal_plan_first_far']=sum(v['plan_far']==v['first_far']for v in rows)
    d['continued']=sum(int(v['plan_follow'])for v in rows)
    d['aborted']=sum(int(v['plan_abort'])for v in rows)
    R.append(dict(g,**d,old=int(a['old']),extra=int(a['extra']),move=int(a['tree']),rank=int(a['rank']),safe=float(a['safe']),
                  paid=int(a['paid']),overlap=int(a['overlap']),cost=int(a['spent']),shared=int(a['shared']),
                  reserve_improvement=(int(a['plan_value'])-int(a['old_plan_value']))/1000))
def table(R):
    row={'cases':len({z['file']for z in R}),'positions':len(R),
         'planner_new_outside_old8':sum(z['rank']>=8 for z in R),
         'planner_first_diff_old':sum(z['move']!=z['old']for z in R),
         'planner_first_diff_extra':sum(z['move']!=z['extra']for z in R),
         'experimental_followed':sum(z['continued']for z in R),'experimental_stopped':sum(z['aborted']for z in R),
         'near_identical_plan_and_first':sum(z['equal_plan_first_far']for z in R)}
    for mode in ('plan','first'):
        for m in ('old','extra','first'):
            if m==mode:continue
            for step in ('near','far'):
                k=mode+'-'+m+'_'+step
                d=collections.defaultdict(float)
                for z in R:d[z['file']]+=z[k]['mean']
                win=[z[k]['mean']for z in R]
                row[k]={'total':sum(win),'max_case_excluded':sum(win)-max(0.,max(d.values())),
                      'wins_ties_losses':[sum(v>0 for v in win),sum(v==0 for v in win),sum(v<0 for v in win)],
                      'positive_gt_16se':sum(z[k]['mean']>1.6*z[k]['se'] for z in R),
                      'negative_gt_16se':sum(z[k]['mean']<-1.6*z[k]['se'] for z in R),
                      'worst_case':min(d.items(),key=lambda w:w[1]),
                      'worst_position':min((z[k]['mean'],z['file'],z['t'],z['bank'])for z in R)}
    return row
G={}
for h in ('pilot','guard'):
    for mode in ('0','1'):
        C=[z for z in R if z['source']==h and z['mode']==mode]
        if not C:continue
        G[h+'-mode-'+mode]=table(C)
        for b in ('0','1'):
            q=[z for z in C if z['bank']==b]
            if q:G[h+'-mode-'+mode+'-bank-'+b]=table(q)
o={'summaries':G,'all_positions':R}
print(json.dumps(o,indent=2))
