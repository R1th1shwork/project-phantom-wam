# Customer case
def cust(m,rate,price=50000,run=1050,reg=20000,maint=6000,soft=6000):
    fx=reg+maint+soft; net=m*(rate-run)-fx
    return dict(m=m,rate=rate,avoided=m*rate,run=m*run,fixed=fx,net=net,roi1=(net-price)/price*100,pay=(price/net*12 if net>0 else None),three=3*net-price)
for n,m,r in(('low',24,2500),('base',48,3500),('high',96,5000)):print(n,cust(m,r))
fx=32000;print('BE yr1',(50000+fx)/2450,'BE ongoing',fx/2450,'for 220%',(160000+fx)/2450,50000/160000*12)
for r in(2000,2500,3000,3500,4000,5000,6000,8000):print(r,'yr1 be missions',round((82000)/(r-1050),1),'ongoing',round(32000/(r-1050),1))
import itertools
print('grid roi');
for m in(24,36,48,72,96):print(m,[round(cust(m,r)['roi1']) for r in(2500,3500,5000,8000)])
# price sensitivity
for p in(40000,50000,65000,80000):print(p,cust(48,3500,price=p))
# company
Y=[2027,2028,2029,2030,2031];U=[0,4,12,30,60];S=[0,30,80,150,200];op=[220,180,320,620,1000]
act=0;cum=0
for y,u,s,o in zip(Y,U,S,op):
    act+=u;rev=u*50+act*12+s*3.5;cg=u*35+act*5+s*1.4;eb=rev-cg-o;cum+=eb
    print(y,u,act,'rev',rev,'cogs',round(cg,1),'gross',round(rev-cg,1),'opex',o,'result',round(eb,1),'cum',round(cum,1))
# imports
for d in(5099,8499,23100,52300,13615):print(d,round(d*3.6725))
print('50k usd',50000/3.6725)
# energy
thr=147.614e-3*9.81;v=55/3.6
print('drag N',thr,'Wh/km prop',thr*1000/3600,'elec @.42',thr*1000/3600/.42)
E32=2.2*14.8;print('Wh',E32,'usable',E32*.8,'range km',E32*.8/(thr*1000/3600/.42),'min',E32*.8/(thr*1000/3600/.42)/55*60)
wk=thr*1000/3600/.42/.85/1000*0.45*1000;print('gCO2/km drone',wk,'truck',.12*2.68*1000,'ratio',.12*2680/wk)
import math
print('swath100m 60deg',2*100*math.tan(math.radians(30)),'km2 in 15min',2*.1*math.tan(math.radians(30))*.7*55*.25)
print('WAM3 T/W',2.5/1.07,'hover power est',(1.07*9.81)**1.5/math.sqrt(2*1.225*math.pi*(.0889**2)*1.3)/.5)
P=(1.07*9.81)**1.5/math.sqrt(2*1.225*math.pi*(.0889**2)*1.3)/.5;print('hover min',E32*.8/P*60)
