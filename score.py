import array, math, sys, wave
rate=44100
mix=[0.]*(24*rate)
def tone(t,n,d,v,bend=0):
    freq=440*2**((n-69)/12)
    for i in range(min(int(rate*d),len(mix)-int(rate*t))):
        u=i/rate
        phase=math.tau*(freq*u+bend*u*u)
        env=min(1,u*100)*math.exp(-4*u/d)*(1-u/d)
        mix[int(rate*t)+i]+=v*env*(math.sin(phase)+.22*math.sin(2*phase))
for bar,root in enumerate([47,43,45,47,43,50,45,47,43,45,43,50]):
    t=bar*2
    tone(t,root-12,2,.21)
    third=3 if root==47 else 4
    for j,k in enumerate([0,7,12,third+12,19,12,third+12,7]):
        tone(t+j*.25,root+k,1,.085)
    if bar in (2,3,4,5,6,8):
        for j in range(4):
            tone(t+j*.5,39,.22,.25,-170)
# Pitched footsteps, mechanical latch, bridge chimes and answering motif
for t in (5.38,5.68,5.98,6.28,6.58,6.8,8,8.29,8.61):
    tone(t,45,.21,.29,-124)
for t in (6.8,17.7):
    tone(t,60,.75,.13,430)
tone(8.45,38,.5,.28,-66)
tone(8.55,79,.9,.12)
for i in range(12):
    t=10.6+i*.27
    tone(t,42,.22,.19,-60)
    tone(t,[62,66,69,74,76,78][i%6]+(i//6)*5,.62,.12)
for i in range(5):
    tone(14.7+i*.75,55,.18,.16,-125)
for t in (0.25,3.78,18.55,21.1):
    for i,k in enumerate([74,78,81,86 if t>15 else 76]):
        tone(t+i*.25,k,1.6,.135)
with wave.open(sys.argv[1],'wb') as out:
    out.setparams((1,2,rate,0,'NONE',''))
    out.writeframes(array.array('h',(int(29000*max(-1,min(1,x))*min(1,(len(mix)-i)/rate)) for i,x in enumerate(mix))).tobytes())
