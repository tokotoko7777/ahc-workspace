import hashlib,json,os,re,subprocess,tarfile,tomllib
from pathlib import Path
kit=Path('run/native')
lock=kit/'tools/Cargo.lock'
entries=tomllib.loads(lock.read_text())['package']
vendor=kit/'vendor'
vendor.mkdir(exist_ok=True)
trg=kit/'download-verified'
trg.mkdir(exist_ok=True)
cache=list(Path('../ahc004_focus_assets/cargo/registry/cache/').glob('index.crates.io-*'))
fingerprint={}
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()
for p in entries:
    if 'source' not in p:continue
    assert p['source']=='registry+https://github.com/rust-lang/crates.io-index'
    name,ver,expected=p['name'],p['version'],p['checksum']
    assert re.fullmatch('[a-zA-Z0-9_-]+',name) and re.fullmatch('[a-zA-Z0-9_+.-]+',ver)
    assert re.fullmatch('[0-9a-f]{64}',expected)
    base=f'{name}-{ver}'
    local=trg/(base+'.crate')
    for c in cache:
        f=c/local.name
        if f.is_file() and sha(f)==expected:
            local=f
            break
    if not local.is_file() or sha(local)!=expected:
        assert str(local).startswith(str(trg))
        subprocess.run(['curl','--fail','--silent','--show-error','--max-time','28','--retry','1',
                    f'https://static.crates.io/crates/{name}/{base}.crate','-o',str(local)],check=True)
    assert sha(local)==expected,(name,ver)
    loc=vendor/base
    with tarfile.open(local) as t:
        ms=[m for m in t.getmembers() if not m.isdir()]
        assert len(ms)<10000 and sum(m.size for m in ms) < 60*1024*1024
        for m in ms:
            pn=Path(m.name)
            assert m.isfile() and pn.parts[0]==base and not pn.is_absolute() and '..' not in pn.parts
            dst=vendor/pn;dst.parent.mkdir(parents=True,exist_ok=True)
            dst.write_bytes(t.extractfile(m).read())
    listing={str(x.relative_to(loc)):sha(x) for x in sorted(loc.rglob('*')) if x.is_file() and x.name!='.cargo-checksum.json'}
    (loc/'.cargo-checksum.json').write_text(json.dumps(dict(files=listing,package=expected),sort_keys=True))
    fingerprint[base]=expected
    print('verified',base,flush=True)
home=kit/'exact-home';home.mkdir(exist_ok=True)
(home/'config.toml').write_text("""[source.crates-io]
replace-with = "pinned-vendor"
[source.pinned-vendor]
directory = "%s"
"""%vendor.resolve())
(kit/'vendor_checksums.json').write_text(json.dumps(fingerprint,indent=2,sort_keys=True)+'\n')
