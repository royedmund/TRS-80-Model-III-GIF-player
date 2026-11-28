#!/usr/bin/env python3
"""Host model of the viewport sweep; not an execution test of the Z80 code."""
for w in range(1,33):
    for h in range(1,33):
        xmax,ymax=max(0,w-16),max(0,h-16)
        positions=[(x,0) for x in range(xmax+1)]
        positions.extend((xmax,y) for y in range(1,ymax+1))
        if ymax:
            positions.extend((x,ymax) for x in range(xmax-1,-1,-1))
        covered=set()
        for x,y in positions:
            covered.update((i,j) for i in range(x,min(x+16,w)) for j in range(y,min(y+16,h)))
        assert len(covered)==w*h,(w,h)
print('PASS: complete coverage for 1,024 supported canvas sizes')
