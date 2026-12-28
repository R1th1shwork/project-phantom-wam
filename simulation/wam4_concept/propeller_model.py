"""Two propellers, then one, then none: a simple power model.
Momentum theory plus blade drag, and a three-number motor model. Not validated."""
import numpy as np
g=9.81;rho=1.12;m=5.72;W=m*g;S=.84;AR=10.7;e=.8;CD0=.036;elec=22.
R=.2285;A=np.pi*R*R;sig=2*.036/(np.pi*R);cd0=.014
# motor (each): sized for hover
Kv=300*2*np.pi/60;Rm=.035;I0=1.1;etaesc=.95
def prop_shaft(T,V,Om,extra=1.0):
    w=-V/2+np.sqrt(V*V/4+T/(2*rho*A));Vt=Om*R
    prof=sig*cd0/8*rho*A*Vt**3*(1+3*(V/Vt)**2)       # blade drag, helical path
    return 1.12*T*(V+w)*extra+prof
def elecP(Ps,Om):
    Q=Ps/Om;I=Q*Kv+I0;U=Om/Kv+I*Rm;return I*U/etaesc,U
def ctlim(T,Om):return T/(rho*A*(Om*R)**2)/sig            # blade loading
def best(T,V,extra=1.0,Oms=np.linspace(60,650,1200),fixed=None):
    r=[]
    for Om in (Oms if fixed is None else [fixed]):
        if ctlim(T,Om)>.11:continue
        P,U=elecP(prop_shaft(T,V,Om,extra),Om)
        if U>22:continue
        r.append((P,Om))
    return min(r) if r else (np.nan,np.nan)
def drag(V,L=None):
    L=W if L is None else L;q=.5*rho*V*V;CL=L/(q*S);return q*S*(CD0+CL*CL/(np.pi*e*AR)),CL
# hover rpm of the pair
Th=W/2;Ph,Omh=best(Th,0.,1.22);print('hover each',round(Ph),'W rpm',round(Omh*60/2/np.pi))
V=11.86;D,CL=drag(V);print('drag',round(D,2),'thrust power',round(D*V,1))
# windmilling-free stopped blades: edge-on (feathered) drag, or flat-plate if fixed pitch
Ab=2*.036*R
def stopped(V,feather):q=.5*rho*V*V;return q*Ab*(.03 if feather else .9)
# fixed pitch: advance ratio ties rpm to V. blade pitch set for hover: about 9 in. geometric pitch
pitch=.20
OmFP=None
def fixedpitch(T,V):
    # find Om where a fixed 0.20 m pitch blade makes T: lift slope model at 0.7R
    r=.7*R;f=lambda Om:0
    Oms=np.linspace(80,650,3000);w=-V/2+np.sqrt(V*V/4+T/(2*rho*A));th=np.arctan(pitch/(2*np.pi*r));al=th-np.arctan((V+w)/(Oms*r))
    Tm=2*.036*R*.8*.5*rho*(Oms*r)**2*np.clip(5.2*al,-1,1.1);i=np.argmax(Tm>=T);return Oms[i] if Tm.max()>=T else np.nan
res={}
Om=fixedpitch(D/2,V);P1=2*elecP(prop_shaft(D/2,V,Om,1.05),Om)[0];res['A both, fixed pitch']=P1
P,Om2=best(D/2,V,1.05);res['B both, variable pitch']=2*P
D1=D+stopped(V,True);P,Om3=best(D1,V);res['C one, other feathered']=P
D1b=D+stopped(V,False);res['C2 one, other stopped flat']=best(D1b,V)[0]
print({k:round(float(v),1) for k,v in res.items()},'rpm',[round(float(x)*60/2/np.pi) for x in(Om,Om2,Om3)])
print('eta',{k:round(D*V/v,3) for k,v in res.items()})
# sawtooth: climb with one propeller at power setting T, glide with both stopped, same average ground speed not forced; compare energy per km and average power
def saw(T,Vc,Vg):
    Dc,_=drag(Vc);Dc+=stopped(Vc,True);s=(T-Dc)/W
    if s<=.005 or s>.35:return None
    vz=Vc*s;P,_=best(T,Vc)
    if not np.isfinite(P):return None
    Dg,_=drag(Vg);Dg+=2*stopped(Vg,True);sink=Vg*Dg/W
    tc=1/vz;tg=1/sink;E=(P+elec)*tc+elec*tg;x=Vc*np.sqrt(1-s*s)*tc+Vg*tg
    return E/x,E/(tc+tg),tc/(tc+tg),vz,sink,P,x
steady=(res['C one, other feathered']+elec)
print('steady one prop: J/m',round(steady/V,2),'W',round(steady,1))
B=[(saw(T,vc,vg),T,vc,vg) for T in np.arange(4.5,24,.5) for vc in np.arange(10.5,15,.4) for vg in np.arange(10.2,14.5,.4)]
B=[b for b in B if b[0]]
r=min(B,key=lambda b:b[0][0]);p=min(B,key=lambda b:b[0][1]);print('best range saw',np.round(r[0],3),r[1:]);print('best endurance saw',np.round(p[0],3),p[1:])
# steady best power for fairness
ss=[]
for v in np.arange(9.9,16,.1):
    d,cl=drag(v)
    if cl>1.0:continue
    P,_=best(d+stopped(v,True),v);ss.append((P+elec,(P+elec)/v,v))
print('steady best power',np.round(min(ss),2),'best range',np.round(min(ss,key=lambda x:x[1]),2))
# sensitivity: how bad must part-load losses be for sawtooth to win
for I0_ in(1.1,2.0,3.0,4.5):
    I0=I0_
    ss=[(best(drag(v)[0]+stopped(v,True),v)[0]+elec,v) for v in np.arange(10.2,14,.3)];s0=min(ss)[0]
    B=[saw(T,vc,vg) for T in np.arange(5,24,1.) for vc in np.arange(10.6,14,.6) for vg in np.arange(10.4,13,.6)];b=min(x[1] for x in B if x)
    bt=min((2*best(drag(v)[0]/2,v,1.05)[0]+elec) for v in np.arange(10.2,14,.3));fp=min(2*elecP(prop_shaft(drag(v)[0]/2,v,fixedpitch(drag(v)[0]/2,v),1.05),fixedpitch(drag(v)[0]/2,v))[0]+elec for v in np.arange(10.2,14,.3))
    print('I0',I0_,'both FP',round(fp,1),'both VP',round(bt,1),'one VP',round(s0,1),'saw',round(b,1),'saw gain %',round((1-b/s0)*100,1))
I0=1.1