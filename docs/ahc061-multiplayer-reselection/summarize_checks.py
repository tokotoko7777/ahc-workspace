import math,json,sys,pathlib
folder=pathlib.Path(sys.argv[1])
out={}
for group,lo,hi in [('two',2,2),('small',3,4),('large',5,8),('multi',3,8),('all',2,8)]:
    res={}
    for f in ['test_cdf','test_replay',*sys.argv[2:]]:
        rows=[list(map(float,line.split())) for line in (folder/(f+'.txt')).read_text().splitlines() if lo<=int(line.split()[1])<=hi]
        if not rows:continue
        z=[sum(col) for col in zip(*rows)]
        n=z[3]
        if f=='test_cdf':
            res[f]=dict(n=n,old_nonpositive=z[4],old_low=z[5]/n,new_low=z[6]/n,expected_low=z[7]/n,old=z[8]/n,new=z[9]/n,expected=z[10]/n,particle_rmse=math.sqrt(z[12]/(n/512*48)),max_residual_error=max(t[13] for t in rows),eps_mismatch=z[14] if lo>2 else None,particle_mismatch=z[15])
        elif f=='test_replay':
            res[f]=dict(tests=n,multi=z[4],sole=z[5],unclaimed=z[6],attack=z[7],defend=z[8],change=z[9],flip=z[10],full_s=z[11],local_s=z[12],speed=z[11]/z[12])
        else:
            res[f]=dict(turns=n,actual_switch=z[4]/n,switch_vs_stay=z[5]/n,predicted_switch=z[6]/n,brier=z[7]/n,linear_mae=z[8]/n,reselect_mae=z[9]/n,linear_rmse=math.sqrt(z[10]/n),reselect_rmse=math.sqrt(z[11]/n),nll=z[12]/sum((r[1]-1)*r[3] for r in rows))
    out[group]=res
print(json.dumps(out,indent=2))
