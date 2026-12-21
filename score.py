import array, math, sys, wave
rate=44100
mix=[0.]*(14*rate)
def tone(t,n,d,v,bend=0):
    freq=440*2**((n-69)/12)
    for i in range(min(int(rate*d),len(mix)-int(rate*t))):
        u=i/rate
        phase=math.tau*(freq*u+bend*u*u)
        env=min(1,u*100)*math.exp(-4*u/d)*(1-u/d)
        mix[int(rate*t)+i]+=v*env*(math.sin(phase)+.22*math.sin(2*phase))
for bar,root in enumerate([50,47,43,45,50,43,50]):
    t=bar*2
    tone(t,root-12,2,.21)
    third=3 if root==47 else 4
    for j,k in enumerate([0,7,12,third+12,19,12,third+12,7]):
        tone(t+j*.25,root+k,1,.12)
    if bar in (2,3,4):
        for j in range(4):
            tone(t+j*.5,39,.22,.25,-170)
for t in (4.9,7.35):
    tone(t,67,.68,.24,600)
    tone(t+1.6,45,.32,.31,-125)
for i,k in enumerate([74,78,81,86]):
    tone(10.7+i*.14,k,1.7,.18)
with wave.open(sys.argv[1],'wb') as out:
    out.setparams((1,2,rate,0,'NONE',''))
    out.writeframes(array.array('h',(int(29000*max(-1,min(1,x))*min(1,(len(mix)-i)/rate)) for i,x in enumerate(mix))).tobytes())
