"""Synthesise every Seat 14C sound. Original output, no samples. Writes Saved/AudioSrc/*.wav."""
import wave
from pathlib import Path
import numpy as np
SR=48000
OUT=Path(__file__).resolve().parents[2]/'Saved'/'AudioSrc'
OUT.mkdir(parents=True,exist_ok=True)
R=np.random.default_rng(417)
def t(s): return np.arange(int(SR*s))/SR
def save(name,x,peak):
    x=np.atleast_2d(x); x=x-x.mean(1,keepdims=True); x=x*(10**(peak/20)/np.abs(x).max())
    with wave.open(str(OUT/f'{name}.wav'),'wb') as w:
        w.setnchannels(len(x)); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x.T*32767).astype('<i2').tobytes())
def noise(s,shape):
    """Shaped noise that is periodic over its length, so loops have no seam."""
    n=int(SR*s); f=np.fft.rfftfreq(n,1/SR); f[0]=1
    a=shape(f)*np.exp(2j*np.pi*R.random(len(f))); a[0]=0
    x=np.fft.irfft(a,n); return x/x.std()
def band(lo,hi,p=0): return lambda f: ((f>lo)&(f<hi))*f**p
def hump(c,w): return lambda f: np.exp(-(np.log2(f/c)/w)**2)
def loop_sine(s,f,phase=0): return np.sin(2*np.pi*round(f*s)/s*t(s)+phase)
def put(x,at,y,g=1.):
    i=int(at*SR)%len(x); k=(np.arange(len(y))+i)%len(x); np.add.at(x,k,y*g)
def env(s,a,d): u=t(s); return np.minimum(u/a,1)*np.exp(-u/d)
def fade(x,a=.004,b=.03):
    x=x.copy(); n=int(a*SR); m=int(b*SR); x[:n]*=np.linspace(0,1,n); x[-m:]*=np.linspace(1,0,m); return x
def bell(f,s,d): u=t(s); return sum(g*np.sin(2*np.pi*f*r*u)*np.exp(-u/(d/r**.7)) for r,g in ((1,1),(2.01,.35),(3.02,.12)))*np.minimum(u/.004,1)
def click(f,d,s=.09): return (np.sin(2*np.pi*f*t(s))+.4*R.standard_normal(int(SR*s)))*np.exp(-t(s)/d)
def pair(f): return np.stack([f(),f()])

# Beds
S=16
cabin=lambda s=S: 1.*noise(s,hump(140,1.6))+.32*noise(s,hump(900,1.5))+.1*noise(s,band(2500,7000,-.5))+.35*loop_sine(s,92)+.2*loop_sine(s,118.5)
save('Bed_Cabin',pair(cabin),-16)
def cargo():
    x=noise(S,hump(70,1.2))+.25*noise(S,hump(420,1.))+.5*loop_sine(S,54)+.3*loop_sine(S,81)
    for at in (3.1,8.7,13.4):
        s=1.1; u=t(s); y=np.sin(2*np.pi*(210+34*np.sin(9*u))*u)*np.sin(np.pi*u/s)**2*(.6+.4*noise(s,band(5,60))); put(x,at+R.random()*.3,y,.28)
    return x
save('Bed_Cargo',pair(cargo),-15)
def kitchen():
    x=.3*noise(S,hump(300,1.8))
    for k in range(13):
        at=R.random()*S; f=R.uniform(2700,4300)
        for j in range(R.integers(2,6)):
            u=t(.075); put(x,at+j*.13,np.sin(2*np.pi*(f+900*np.sin(38*u))*u)*np.sin(np.pi*u/.075)**2,R.uniform(.12,.5))
    for k in range(S): put(x,k,click(2100 if k%2 else 1750,.006,.03),.35)
    return x
save('Bed_Kitchen',pair(kitchen),-20)
def gate():
    x=.55*noise(S,hump(180,1.5))
    for _ in range(9):
        c=R.uniform(260,900); v=noise(S,hump(c,.35)); m=np.clip(noise(S,band(1.2,5)),0,None); x+=.3*v*m
    return x
g=pair(gate); ding=np.concatenate([bell(784,.5,.5),bell(622,1.6,.7)]); [put(c,5.2,ding,.8) for c in g]
save('Bed_Gate',g,-17)
def night():
    x=.4*noise(S,hump(240,1.7))
    for f,rate,gn in ((4150,2.,.42),(4600,1.5,.25)):
        for k in range(int(S*rate)):
            for j in range(4): u=t(.022); put(x,k/rate+j*.034,np.sin(2*np.pi*f*u)*np.sin(np.pi*u/.022),gn)
    return x
save('Bed_Night',pair(night),-22)
def study():
    x=.5*noise(S,hump(160,1.6))
    for k in range(S): put(x,k,click(1450 if k%2 else 1150,.012,.06),1.5)
    return x
save('Bed_Study',pair(study),-21)
# Score. D, A, E from the project's motif; E falls to E flat under pressure.
def pad(fs,s=S):
    x=np.zeros(int(S*SR)); n=len(fs); L=S/n
    for i,ch in enumerate(fs):
        d=L*1.7; u=t(d); e=np.sin(np.pi*u/d)**1.5
        for f in ch:
            for det in (-.6,.7): put(x,i*L,np.sin(2*np.pi*(f+det)*u+R.random()*6)*e,.5); put(x,i*L,np.sin(4*np.pi*f*u)*e,.08)
    return x
save('Score_Menu',pair(lambda: pad([(73.4,146.8,220),(73.4,220,329.6),(98,146.8,293.7),(73.4,220,329.6)])),-15)
def tense():
    x=.8*pad([(73.4,110),(73.4,155.6)])+.18*noise(S,hump(300,.8))
    for k in range(S):
        for o,g in ((0,1),(.24,.6)): u=t(.3); put(x,k+o,np.sin(2*np.pi*(46+26*np.exp(-u*30))*u)*np.exp(-u/.075),2.1*g)
    return x
save('Score_Tension',pair(tense),-14)

# Story cues
u=t(5.); w=np.clip(u/2.,0,1); f=1900+500*w
steam=noise(5,hump(3200,.5))*w*.45+np.sin(2*np.pi*np.cumsum(f+14*np.sin(70*u))/SR)*w
alarm=np.sign(np.sin(2*np.pi*np.where((u*3.2)%1<.5,960,720)*u))*.45
m=np.clip((u-2.6)/.7,0,1); save('Kettle',fade(steam*(1-m)+alarm*m,.02,.35),-9)
u=t(1.7); save('Phone',fade((np.sin(2*np.pi*162*u)+.4*np.sin(2*np.pi*324*u)+.15*R.standard_normal(len(u)))*(((u%.85)<.5))),-13)
x=np.zeros(int(1.2*SR))
for k in range(26): put(x[:],min(1.1,abs(R.normal(.35 if k%2 else .75,.16))),bell(R.uniform(3300,6100),.05,.012),R.uniform(.3,1))
save('Tin',fade(x),-12)
save('Chime',fade(np.concatenate([bell(1046,.75,.4),bell(1046,1.8,.6)])),-11)
u=t(7); save('Takeoff',np.stack([fade(noise(7,hump(110,1.7))*np.sin(np.pi*np.clip(u/7,0,1))**1.2+.3*noise(7,hump(1500,1.1))*np.sin(np.pi*u/7)**2,.1,.8) for _ in 'LR']),-9)
x=noise(5.5,hump(75,1.3))*np.exp(-t(5.5)/2.2);
for at in (.05,.42,.7): put(x,at,np.sin(2*np.pi*48*t(.5))*np.exp(-t(.5)/.11),7)
x+=.6*noise(5.5,hump(2100,.9))*np.exp(-((t(5.5)-1.3)/1.1)**2); save('Landing',fade(x,.004,.8),-6)
u=t(1.6); shot=R.standard_normal(len(u))*np.exp(-u/.018)*3+noise(1.6,hump(500,1.8))*np.exp(-u/.16)+1.6*np.sin(2*np.pi*(55+90*np.exp(-u*40))*u)*np.exp(-u/.1); save('Shot',fade(np.tanh(shot),.0005,.3),-4)
save('ShotFar',fade(noise(1.6,hump(170,1.2))*np.exp(-u/.13)+np.sin(2*np.pi*52*u)*np.exp(-u/.12),.001,.3),-9)
x=np.zeros(int(1.6*SR))
for at in (0,.34,.68): put(x[:],at,np.sin(2*np.pi*(84+60*np.exp(-t(.35)*50))*t(.35))*np.exp(-t(.35)/.06)+.4*noise(.35,hump(700,1))*np.exp(-t(.35)/.02),1)
save('Bang',fade(x),-7)
x=np.zeros(int(.5*SR)); put(x,0,click(2400,.008)); put(x,.13,click(1300,.02),1.3); save('Latch',fade(x),-11)
u=t(1.8); save('Radio',fade(noise(1.8,band(500,3200,-.4))*(.35+.65*(np.sin(2*np.pi*3.1*u)>-.2))*np.exp(-u/1.4)+1.2*np.sin(2*np.pi*1250*u)*(u<.09)),-15)
u=t(1.7); save('Hatch',fade(np.sin(2*np.pi*(150+60*u+12*np.sin(31*u))*u)*np.sin(np.pi*u/1.7)*.5*(1+noise(1.7,band(8,50)))+2.4*np.sin(2*np.pi*62*u)*np.exp(-np.clip(u-1.25,0,9)/.07)*(u>1.25)),-9)
u=t(1.6); save('Lights',fade(click(180,.03,1.6)*1.4+.12*np.sign(np.sin(2*np.pi*100*u))*np.exp(-u/.5)),-9)
u=t(3); save('Sting',fade(np.sin(2*np.pi*(41+30*np.exp(-u*9))*u)*np.exp(-u/.7)+.25*noise(3,hump(240,.9))*np.exp(-u/.5)+.16*np.sin(2*np.pi*155.6*u)*np.exp(-u/1.1),.002,.5),-6)
u=t(1.1); save('Impact',fade(np.sin(2*np.pi*(60+50*np.exp(-u*30))*u)*np.exp(-u/.09)+.5*noise(1.1,hump(900,1.3))*np.exp(-u/.05)),-7)
for k in range(4):
    u=t(.17); f=R.uniform(62,78); save(f'StepSoft{k}',fade(np.sin(2*np.pi*f*u)*np.exp(-u/.028)+.35*noise(.17,hump(520,1.2))*np.exp(-((u-.03)/.025)**2)),-13+R.uniform(-1,1))
    save(f'StepHard{k}',fade(click(R.uniform(150,190),.02,.17)+.5*noise(.17,hump(1700,.8))*np.exp(-u/.014)),-14+R.uniform(-1,1))
# Interface
save('UiMove',fade(click(1500,.004,.05)),-24)
save('UiNext',fade(np.sin(2*np.pi*520*t(.08))*np.exp(-t(.08)/.018)),-25)
save('UiSelect',fade(np.sin(2*np.pi*587*t(.16))*np.exp(-t(.16)/.04)+.5*np.sin(2*np.pi*880*t(.16))*np.exp(-t(.16)/.03)),-18)
save('UiBack',fade(np.sin(2*np.pi*392*t(.14))*np.exp(-t(.14)/.035)),-19)
x=np.zeros(int(2*SR)); [put(x,a,bell(f,1.6,.6),g) for a,f,g in ((0,293.7,1),(.16,440,.8))]; save('Evidence',fade(x[:int(1.9*SR)],.004,.3),-14)
save('Tick',fade(click(1900,.007,.05)),-15)
x=np.zeros(int(.7*SR)); [put(x,a,np.sin(2*np.pi*(44+22*np.exp(-t(.25)*28))*t(.25))*np.exp(-t(.25)/.055),g) for a,g in ((0,1),(.2,.7))]; save('Heart',fade(x),-9)
save('Miss',fade(np.sin(2*np.pi*(160-90*t(.45))*t(.45))*np.exp(-t(.45)/.13)),-12)
save('Good',fade(bell(587,.9,.28)+.6*np.roll(bell(880,.9,.28),int(.07*SR))),-17)
print(len(list(OUT.glob('*.wav'))),'files')
