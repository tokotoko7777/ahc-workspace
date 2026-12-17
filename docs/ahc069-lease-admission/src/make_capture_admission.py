from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'capture_snapshots.py').read_text()
s=s.replace('duration=end-now;density=value/(size*duration);hold=False','duration=end-now;density=value/(size*duration);hold=False;cutoff=0.')
s=s.replace('            hold=density<.94*(obs_d/idx)*(x/6)','            cutoff=.94*(obs_d/idx)*(x/6);hold=density<cutoff')
s=s.replace('        obs_p+=duration;obs_q+=size;obs_d+=min(4.,density)','        hist=(obs_p,obs_q,obs_d)\n        obs_p+=duration;obs_q+=size;obs_d+=min(4.,density)')
a=s.index('        if 50<=idx<m-20')
b=s.index('        for j,data in change:',a)
s=s[:a]+'''        if 65<=idx<m-96 and nmove==0 and free>=size and cutoff>0. and .55<=density/cutoff<=1.65:
            old_current=int(bool(loc));part=old_current
            dat=b'\\n'.join([bang[0],*terrains])+b'\\n'
            dat+=f'{idx} {now} {end} {size} {value} {old_current} {nmove} {net}\\n{len(groups)}\\n'.encode()
            for j,(e,p,v,l,c) in groups.items():
                dat+=f'{j} {e} {p} {v} {l} '.encode()
                dat+=(' '.join(f'{x} {y}'for x,y in c)+'\\n').encode()
            dat+=(' '.join(map(str,hist))+'\\n').encode()
            dat+=(str(idx)+'\\n').encode()
            dat+=''.join(' '.join(map(str,x))+'\\n' for x in rows[:idx]).encode()
            outcomes[part].append((idx,dat,free,net,nmove))
'''+s[b:]
s=s.replace("    sel=sampling(r['seed'],'reloc-success',outcomes[1],6)+sampling(r['seed'],'initial-failure',outcomes[0],8)",
            "    sel=sampling(r['seed'],'admit-accept',outcomes[1],9)+sampling(r['seed'],'admit-refuse',outcomes[0],9)")
s=s.replace("        out=q.dest/f'{key}-{fid:04}.state';out.write_bytes(dat)",
'''        out=q.dest/f'{key}-{fid:04}.state';out.write_bytes(dat)
        future=q.dest/f'{key}-{fid:04}.future'
        future.write_text(f"{96}\\n"+''.join(' '.join(map(str,x))+'\\n' for x in rows[fid+1:fid+97]))''')
(p/'capture-admission.py').write_text(s)
