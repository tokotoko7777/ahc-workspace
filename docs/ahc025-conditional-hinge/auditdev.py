from evidence import *
for tag,cohort,n,arms in (
 ('probe','probe',128,['base']),
 ('naturalA-old','naturalA',108,['base','long']),
 ('naturalA-ep','naturalA',108,['arms0','ep18','adf05','ep05','adf18']),
 ('naturalA-window','naturalA',108,['pure','cap','capPure','tilt','tiltPure']),
 ('naturalA-strong','naturalA',108,['old220','capep','tiltep']),
 ('naturalA-c','naturalA',108,['solver','raw','oldwork','shadow','short']),
 ('naturalB','naturalB',156,['base','old220','pure','cap','tilt','capPure']),
 ('naturalB-c','naturalB',156,['solver','oldwork','shadow','short','capep','tiltep']),
 ('targetA','targetA',84,['base','old220','pure','cap','tilt']),
 ('targetB','targetB',84,['base','old220','pure','cap','tilt']),
 ('targetA-c','targetA',84,['solver','oldwork']),
 ('targetB-c','targetB',84,['solver','oldwork']),
 ('dev-edge','dev-edge',20,['base','oldwork','solver'])):
 d=audit(tag,cohort,n,arms,proof=False)
 print(tag,n*len(arms),max(float(r['wall']) for rows in d.values()for r in rows.values()))
print('distinct',check_partition())
