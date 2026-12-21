"""A little music-box waltz and hand-synthesized foley."""
import numpy as np
import wave,sys
R=44100
mix=np.zeros((92*R,2))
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
for i in range(46):
    at=i*2
    if at in (14,26,28,40,52,72):continue
    c=[0,1,2,3,4,5,0,1][i%8]
    if i>=39:c=[3,4,1,2,3,5,0][i-39]
    ns=chords[c]
    for j,n in enumerate(ns):
        note(at+.05*j,n+12,2.5,.033,(j-1.5)*.2,'pad')
    note(at,ns[0]-12,1.95,.158)
    for j in (1,2):
        for k,n in enumerate(ns[1:]):
            note(at+j*2/3+.017*k,n,.78,.044,.2)
    for j,n in enumerate(melody[c]):
        if i==45:n=[76,67,72,84][j]
        if 52<=at<=56 and j>0:continue
        sec=at+[0,.66,1,1.33][j]
        note(sec,n,1.29,.13,-.14)
        note(sec+.17,n,.85,.032,.45)
# Alternating footsteps, synchronized to the world-space plants.
for start,step,n,pan in [(4.45,.328,15,-.4),(5.9,.328,15,.4),(42.72,.285,7,-.45),(43.06,.285,7,.14),(47.49,.34,7,-.4),(47.18,.34,7,.26),(64.25,.48,3,-.2)]:
    for i in range(n):
        sound(start+step*(i+1),172+i%2*60,.13,.115,pan,'pop',-950)
for j,f in enumerate((16,29,53,74)):
    for k in range(3):
        sound(f-3+k,930+120*k,.155,.114,0,'pop')
    for dt in (0,.082):
        sound(f+dt,0,.052,.82,0,'air')
        sound(f+dt,340,.09,.27,0,'pop',-2950)
    sound(f+.35,0,.62,.15,0,'air')
    sound(f+.4,224,.61,.046,0,'pad',-82)
    for k,n in enumerate([[76,72],[76,72,67],[84,81,77,72],[72,76,79,84]][j]):
        note(f+1.18+k*.17,n,.8,.128)
sound(39.16,0,3.3,.26,-.24,'air')
sound(40.05,430,1.2,.09,.22,'pad',350)
sound(41.27,830,1.1,.087,-.27,'pad',-528)
sound(42.12,212,.33,.25,-.25,'pop',-295)
# Sliding fabric, a gust, takeoff, and two distinct landing sounds
sound(42.34,0,2.33,.113,-.32,'air')
sound(44.28,0,2.23,.285,-.49,'air')
sound(44.86,237,.52,.152,-.47,'pad',1040)
sound(45.62,112,.33,.39,-.44,'pop',-240)
sound(46.22,548,.29,.154,-.42,'pop',-640)
for j,n in enumerate((76,79,84,88)):
    note(46.28+j*.115,n,.94,.11,-.27)
for a,pan,count in [(57.4,.38,9),(59.29,-.37,7)]:
    for k in range(count):
        sound(a+.46*k,448+35*(k%3)+pan*136,.25,.122,pan,'pop',636)
for i in range(4):sound(81+i*.62,0,.68,.115,0,'air')
for j in range(46):sound(j*2,0,3,.014,-.22 if j%2 else .22,'air')
mix[-R:]*=np.linspace(1,0,R)[:,None]
with wave.open(sys.argv[1],'wb') as f:
    f.setparams((2,2,R,0,'NONE',''))
    f.writeframes((np.tanh(mix*1.72)*31200).astype('<i2').tobytes())
