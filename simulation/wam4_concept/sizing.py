"""WAM-4 concept sums: weight, hover, cruise, solar flight and station energy.
Every input is an estimate. Nothing here has been measured."""
import numpy as np, json
g=9.81; rho=1.12   # warm sea-level air, about 40 C
core=dict(body=0.95,tail=0.42,thrust_unit=0.78,avionics=0.42,wiring_misc=0.20,payload=0.35,battery=1.35)
core_m=sum(core.values())
wings={'City':dict(b=1.60,S=0.38,m=0.48,cell=0.0),'Coast':dict(b=2.20,S=0.55,m=0.78,cell=0.0),'Solar':dict(b=3.00,S=0.84,m=1.25,cell=0.58)}
batt=324.0; use=0.80
D=0.457; A=np.pi*D*D/4*1.0; FM=0.55; coax=1.22      # coaxial pair: about 22% extra induced power for the same thrust and disc
eta_c=0.55; elec=22.0                              # W: flight computer, radio, sensors, small AI computer average
CD0=0.036; e=0.80
def hover(m): 
    T=m*g; return T**1.5/np.sqrt(2*rho*A)*coax/FM
out={}
for n,w in wings.items():
    m=core_m+w['m']; W=m*g; AR=w['b']**2/w['S']
    Ph=hover(m)*1.10
    V=np.linspace(8,34,521); q=.5*rho*V*V; CL=W/(q*w['S']); CD=CD0+CL**2/(np.pi*e*AR)
    ok=CL<=0.85
    P=q*w['S']*CD*V/eta_c+elec; P=np.where(ok,P,np.nan)
    i=np.nanargmin(P); r=np.nanargmin(P/V)
    Vs=np.sqrt(2*W/(rho*w['S']*1.25))
    Eh=Ph*90/3600                       # 90 s of hover per flight, both ends together
    t=(batt*use-Eh)/P[r]
    out[n]=dict(span=w['b'],area=w['S'],AR=round(AR,1),mass=round(m,2),hoverW=round(Ph),hoverA=round(Ph/21.6,1),stall_kmh=round(Vs*3.6,1),cruise_kmh=round(V[r]*3.6,1),cruiseW=round(P[r]),LD=round((CL/CD)[r],1),hover_Wh=round(Eh,1),hours=round(t,2),range_km=round(t*V[r]*3.6),minW=round(P[i]),minV=round(V[i]*3.6,1))
print('core mass',round(core_m,2)); [print(k,v) for k,v in out.items()]
# sun: clear-sky horizontal irradiance at 24.5 N
lat=np.radians(24.5)
def ghi(day,h):
    d=np.radians(23.45*np.sin(np.radians(360*(284+day)/365))); H=np.radians(15*(h-12))
    c=np.sin(lat)*np.sin(d)+np.cos(lat)*np.cos(d)*np.cos(H)
    return np.where(c>0.03,1098*np.maximum(c,0.03)*np.exp(-0.057/np.maximum(c,0.03)),0)   # Haurwitz clear-sky
h=np.arange(0,24,1/60)
cell=0.58; eff=0.22*0.86*0.93*0.95    # cell x heat loss x electronics x angle and cover
dusty=0.85
sol={}
Pmin=out['Solar']['minW']; Eh=out['Solar']['hover_Wh']
for lab,day in(('June',172),('December',355)):
    s=ghi(day,h)*cell*eff*dusty
    best=None
    for h0 in np.arange(5,18,.25):
        E=batt-0.5*Eh;k=int(h0*60);t=0;tr=[]
        while k<len(h) and E>batt*(1-use)+0.5*Eh:
            E=min(batt,E+(s[k]-Pmin)/60);tr.append((h[k],E,s[k]));k+=1;t+=1
        if best is None or t>best[0]: best=(t,h0,tr)
    sol[lab]=dict(peakW=round(float(s.max()),1),kWh_m2=round(float(ghi(day,h).sum()/60/1000),2),hours=round(best[0]/60,1),start=float(best[1]))
print(sol,'Pmin',Pmin)
# station
kWp=1.76; PR=0.72
for lab,day in(('June',172),('December',355)):
    gen=kWp*ghi(day,h).sum()/60/1000*PR
    house=24*(18+25)/1000+(1.6 if lab=='June' else 0.3)   # computer, links, weather + box cooling
    per=batt*use/0.90/1000
    n=(gen-house)/per
    print(lab,'gen',round(gen,2),'house',round(house,2),'per flight',round(per,3),'flights by energy',round(n,1))
print('station battery 5.12 kWh -> nights',round(5.12*.8/(24*(43)/1000+1.6),2))
# side wind on the parked aircraft, standing on its tail
m=out['Solar']['mass']; base=0.283   # half of the 566 mm foot square
for v in(4,6,8,10): print('wind',v,'overturn/restoring', round(.5*rho*v*v*1.1*wings['Solar']['S']*0.93/(m*g*base),2))
