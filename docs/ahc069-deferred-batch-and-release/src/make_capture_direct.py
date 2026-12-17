from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'capture_snapshots.py').read_text()
s=s.replace("            part=old_current","            part=old_current")
s=s.replace("        obs_p+=duration;obs_q+=size;obs_d+=min(4.,density)","        hist=(obs_p,obs_q,obs_d)\n        obs_p+=duration;obs_q+=size;obs_d+=min(4.,density)")
a=s.index("        if 50<=idx<m-20")
b=s.index("        for j,data in change:",a)
s=s[:a]+'''        if 36<=idx<m-24 and not hold and loc and nmove==0 and free*100<capacity*56:
            dat=b'\\n'.join([bang[0],*terrains])+b'\\n'
            dat+=f'{idx} {now} {end} {size} {value} 1 {nmove} {net}\\n{len(groups)}\\n'.encode()
            for j,(e,p,v,l,c) in groups.items():
                dat+=f'{j} {e} {p} {v} {l} '.encode()
                dat+=(' '.join(f'{x} {y}'for x,y in c)+'\\n').encode()
            dat+=(' '.join(map(str,hist))+'\\n').encode()
            outcomes[1].append((idx,dat,free,net,nmove))
'''+s[b:]
s=s.replace("    sel=sampling(r['seed'],'reloc-success',outcomes[1],6)+sampling(r['seed'],'initial-failure',outcomes[0],8)",
            "    sel=sampling(r['seed'],'direct-fee-preserve',outcomes[1],12)")
s=s.replace("        out=q.dest/f'{key}-{fid:04}.state';out.write_bytes(dat)",
'''        out=q.dest/f'{key}-{fid:04}.state';out.write_bytes(dat)
        # Evaluation-only next actual rows. Never concatenated to the choice input.
        future=q.dest/f'{key}-{fid:04}.future'
        future.write_text(f"{24}\\n"+''.join(' '.join(map(str,x))+'\\n' for x in rows[fid+1:fid+25]))''')
(p/'capture-direct.py').write_text(s)
