"""A little music-box waltz and hand-synthesized foley."""
import numpy as np
import wave,sys
R=44100
mix=np.zeros((82*R,2))
rng=np.random.default_rng(14)
tau=2*np.pi
def sound(at,hz,dur,vol,pan=0,kind='pluck',slide=0):
    offset=int(at*R)
    t=np.arange(min(len(mix)-offset,int(R*dur)))/R
    u=t/dur
    phase=tau*(t*hz+t*t*slide/2)
    env=np.minimum(1,t*120)*np.minimum(1,(dur-t)*28)
    if kind=='air':
        n=rng.normal(size=len(t))
        sig=np.convolve(n,np.ones(8)/8,mode='same')*np.sin(np.pi*u)**2
    elif kind=='pad':
        sig=(np.sin(phase)+.52*np.sin(phase*1.006))*np.sin(u*np.pi)
    elif kind=='pop':
        sig=np.sin(phase)*np.exp(-6*u)
    else:
        sig=(np.sin(phase)+.32*np.sin(phase*2.007)+.16*np.sin(phase*3.01)+.085*np.sin(phase*4.19))*np.exp(-4*u)
    mix[offset:offset+len(t)]+=(vol*env*sig)[:,None]*[1-pan,1+pan]
def note(at,n,d,v,pan=0,k='pluck'):
    sound(at,440*2**((n-69)/12),d,v,pan,k)
chords=[[48,52,55,59],[43,47,50,55],[45,48,52,55],[41,45,48,52],[50,53,57,60],[43,47,50,53]]
melody=[[76,79,83,81],[79,74,71,74],[72,76,79,76],[77,76,72,69],[74,77,81,84],[83,79,77,74]]
for i in range(41):
    at=i*2
    if 26<=at<32 or 36<=at<42 or 64<=at<68:continue
    c=[0,1,2,3,4,5,0,1][i%8]
    if i>=34:c=[3,4,1,2,3,5,0][i-34]
    ns=chords[c]
    for j,n in enumerate(ns):
        note(at+.05*j,n+12,2.5,.033,(j-1.5)*.2,'pad')
    note(at,ns[0]-12,1.95,.158)
    for j in (1,2):
        for k,n in enumerate(ns[1:]):
            note(at+j*2/3+.017*k,n,.78,.044,.2)
    for j,n in enumerate(melody[c]):
        if i==40:n=[76,67,72,84][j]
        if 42<=at<=46 and j>0:continue
        sec=at+[0,.66,1,1.33][j]
        note(sec,n,1.29,.13,-.14)
        note(sec+.17,n,.85,.032,.45)
for start,end,count,side in [(5.7,13.2,15,-.45),(13,18.8,11,.45),(52,56.4,6,0)]:
    for j in range(1,count+1):
        u=np.interp(j/count,np.linspace(0,1,501)**2*(3-2*np.linspace(0,1,501)),np.linspace(0,1,501))
        sound(start+(end-start)*u,185+j%2*54,.133,.18,side,'pop',-850)
for a,d in [(26,1.9),(29,2.8),(36,1.95),(63.1,1.95)]:
    sound(a,0,d,.125,.3,'air')
    for j in range(4):sound(a+d*j/5,315+63*j,.28,.073,.26,'pop',456)
for a in (38,65.32):
    sound(a-.08,0,.54,.64,.24,'air')
    sound(a,950,.48,.26,.23,'pop',-1800)
    sound(a+.1,186,.48,.39,-.22,'pop',-330)
    for j,n in enumerate([84,88,86,83,81,79,76,74,72,69,67,64]):
        note(a+.15+.125*j,n,.6,.12,.5-j*.08)
for i in range(11):
    sound(46.22+.39*i,525+58*(i%3),.23,.115,.28,'pop',590)
for a in [55.94,56.12]:
    sound(a,412,.22,.24,0,'pop',1950)
for i,n in enumerate([72,76,79,83,84,88]):
    note(56.15+i*.12,n,1.68,.135)
for j in range(41):sound(j*2,0,3,.014,-.22 if j%2 else .22,'air')
mix[-R:]*=np.linspace(1,0,R)[:,None]
with wave.open(sys.argv[1],'wb') as f:
    f.setparams((2,2,R,0,'NONE',''))
    f.writeframes((np.tanh(mix*1.72)*31200).astype('<i2').tobytes())
