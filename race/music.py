"""Original stereo synth score. Event times are in seconds from the opening shot."""
import numpy as np
import wave,sys
R=44100
mix=np.zeros((150*R,2))
rng=np.random.default_rng(404)
tau=np.pi*2

def sound(start,duration,hz,gain,kind='bell',pan=0,bend=0):
    offset=round(start*R)
    t=np.arange(min(int(duration*R),len(mix)-offset))/R
    u=t/duration
    phase=tau*(hz*t+bend*t*t*.5)
    env=np.minimum(1,t*200)*np.minimum(1,(duration-t)*50)
    if kind=='bell':
        wavelet=(np.sin(phase)+.33*np.sin(phase*2.01)+.13*np.sin(phase*3))*np.exp(-4*u)
    elif kind=='bass':
        wavelet=np.tanh(1.6*np.sin(phase)+.39*np.sin(2*phase))*np.exp(-1.5*u)
    elif kind=='pad':
        wavelet=(np.sin(phase)+.8*np.sin(phase*1.005)+.4*np.sin(phase*.997))*np.sin(np.pi*u)
    elif kind=='kick':
        wavelet=np.sin(tau*(49*t+3*(1-np.exp(-t*48))))*np.exp(-6*u)
    elif kind=='air':
        noise=rng.normal(size=len(t))
        wavelet=np.convolve(noise,np.ones(22)/22,'same')*np.sin(np.pi*u)
    else:
        noise=rng.normal(size=len(t))
        wavelet=(noise-np.roll(noise,1))*.4*np.exp(-6*u)
    mix[offset:offset+len(t)]+=((wavelet*gain*env)[:,None]*[1-pan,1+pan])

def note(t,n,d,v,*args):
    sound(t,d,440*2**((n-69)/12),v,*args)

for bar in range(75):
    t=bar*2
    chords=([45,41,48,43] if t<44 else [38,41,45,43] if t<94 else [45,48,41,43])
    root=chords[bar%4] if t<138 else [48,43,45,41,48,48][bar-69]
    third=3 if root in (45,38) else 4
    chord=[0,third,7,12,14,19]
    for i,n in enumerate(chord[:3]):
        note(t,root+12+n,2.25,.032,'pad',(i-1)*.33)
    if 6<=t<10 or 48<=t<52 or 92<=t<94 or 126<=t<130:
        continue
    if 10<=t<138:
        for j in range(4):
            sound(t+j*.5,.39,0,.34,'kick')
            sound(t+j*.5+.25,.14,0,.09,'hat',.25)
            if j%2:sound(t+j*.5,.25,0,.24,'hat',-.15)
            note(t+j*.5+.07,root-[12,12,5,0][j],.42,.19,'bass')
    melody=([0,2,3,4,3,2,1,2] if bar%2==0 else [5,3,2,0,2,1,2,3])
    for j,k in enumerate(melody):
        if t<10 or t>138:
            if j%2:continue
        if t<94 and j in (3,6):continue
        note(t+j*.25,root+12+chord[k],.57,.097,'bell',.32*np.sin(j))
        note(t+j*.25+.1875,root+12+chord[k],.33,.032,'bell',-.4)
    if 130<=t<138:
        for j in range(16):sound(t+j*.125,.065,0,.082,'hat',(-1)**j*.47)

for i in range(4):sound(7+i,.6,880 if i==3 else 440,.28)
for i,t in enumerate([19,25,31,56,63,70,106,113,120]):
    for k,n in enumerate([76,83,88,95] if i%3==2 else [76,83]):
        note(t+k*.104,n,.65,.18,'bell',.18*(-1)**k)
for t in (34,85,122,130):
    sound(t-.2,1.65,0,.43,'air')
    sound(t,1.4,92,.14,'bell',0,360)
for t in (48,75,94):
    sound(t,.64,0,.45,'kick')
    sound(t,.66,0,.5,'hat')
    sound(t,.72,135,.27,'bass',0,-155)
sound(91,3,0,.35,'air')
for j,n in enumerate([72,76,79,84,88,91]):
    note(138+j*.16,n,1.65,.22)
sound(138,4,0,.23,'air')

# Engine harmonics follow acceleration, impact and gear changes.
phase=0
for sec in range(150):
    t=sec+np.arange(R)/R
    hz=np.interp(t,[0,10,14,34,35,39,40,48,48.6,51,53,85,87,90,92,94,130,131,138,144,150],
        [35,39,85,85,124,124,85,85,52,52,85,85,115,115,64,85,85,142,142,35,32])
    ph=phase+tau*np.cumsum(hz+3*np.sin(2*t)+.7*np.sin(18*t))/R
    phase=ph[-1]
    mix[sec*R:(sec+1)*R]+=(.037*(np.sin(ph)+.42*np.sin(ph*2)+.25*np.sin(ph*3)))[:,None]
mix[:R]*=np.linspace(0,1,R)[:,None]
mix[-2*R:]*=np.linspace(1,0,2*R)[:,None]
with wave.open(sys.argv[1],'wb') as f:
    f.setparams((2,2,R,0,'NONE',''))
    f.writeframes((np.tanh(mix*1.42)*31500).astype('<i2').tobytes())
