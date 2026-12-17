#!/usr/bin/env python3
"""Check the frozen D arithmetic on three fixed illustrative quadruples, not contest outputs."""
def paired_d(original, fixed, old_p, new_p):
    args=(original,fixed,old_p,new_p)
    if any(type(x) is not int or x < 0 for x in args):
        raise ValueError("nonnegative integer absolute keys needed")
    return (fixed-new_p)-(original-old_p)

def main():
    for values,expected in (
        ((35,34,35,33),1),
        ((35,34,34,33),0),
        ((35,34,35,34),0),
    ):
        got=paired_d(*values)
        if got!=expected: raise AssertionError(values)
        print("A_O,A_F,A_Pold,A_Pnew =",values,"D =",got)
if __name__=="__main__":
    main()

