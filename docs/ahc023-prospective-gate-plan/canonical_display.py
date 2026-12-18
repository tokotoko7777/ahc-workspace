"""Canonical whitespace checker for future known-authorized 20x20 AHC023 bytes.
This library does not generate, open, or score any cases."""
def canonical(raw: bytes) -> bytes:
    token=raw.split()
    t,h,w,i0=map(int,token[:4])
    if (t,h,w)!=(100,20,20) or not 0<=i0<h:
        raise ValueError("not the standard official geometry")
    rows=token[4:4+(h-1)+h]
    if len(rows)!=2*h-1:
        raise ValueError("wall missing")
    for u,row in enumerate(rows):
        if len(row)!=(w if u<h-1 else w-1) or set(row)-{48,49}:
            raise ValueError("wall malformed")
    i=4+len(rows)
    k=int(token[i]);x=list(map(int,token[i+1:]))
    if len(x)!=2*k or not 1<=k<=t*h*w or any(not 1<=s<d<=t for s,d in zip(x[::2],x[1::2])):
        raise ValueError("crop data malformed")
    data=[f"{t} {h} {w} {i0}".encode(),*rows,str(k).encode()]
    data.extend(f"{s} {d}".encode() for s,d in zip(x[::2],x[1::2]))
    return b"\n".join(data)+b"\n"

def normalize(raw: bytes) -> bytes:
    return b" ".join(raw.split())+b"\n"

if __name__=="__main__":
    # Artificial whitespace witness only, not an official/held/fresh case.
    sample=b"100 20 20 0\n"+(b"0"*20+b"\n")*19+(b"0"*19+b"\n")*20+b"1\n8 10\n"
    spaces=sample.replace(b" ",b"  \t").replace(b"\n",b"\r\n")
    assert canonical(sample)==sample and canonical(spaces)==sample
    assert normalize(sample)==normalize(spaces)
    print("artificial formatting only: exact raw/normal canonical witness")
