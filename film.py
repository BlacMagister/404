import bpy as b, os, random
from math import sin, cos, pi
from mathutils import Vector
from functools import lru_cache
random.seed(404)
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=6
s.cycles.use_denoising=False
s.cycles.max_bounces=0
s.render.resolution_x,s.render.resolution_y=1280,720
s.render.resolution_percentage=int(os.getenv('SIZE','100'))
s.render.fps=24
s.view_settings.view_transform='Standard'
s.render.filepath=os.environ['FRAMES']+'/'
s.world=b.data.worlds.new('Peach')
s.world.use_nodes=True
sky=s.world.node_tree
direction=sky.nodes.new("ShaderNodeTexCoord")
split=sky.nodes.new("ShaderNodeSeparateXYZ")
sky.links.new(direction.outputs["Generated"],split.inputs[0])
offset=sky.nodes.new("ShaderNodeMath")
offset.operation="MULTIPLY_ADD"
offset.inputs[1].default_value=-1.25
offset.inputs[2].default_value=.34
sky.links.new(split.outputs[2],offset.inputs[0])
gradient=sky.nodes.new("ShaderNodeValToRGB")
gradient.color_ramp.elements[0].color=(.15,.32,.85,1)
gradient.color_ramp.elements[1].color=(1,.34,.4,1)
gradient.color_ramp.elements.new(.33).color=(1,.74,.44,1)
sky.links.new(offset.outputs[0],gradient.inputs[0])
sky.links.new(gradient.outputs[0],sky.nodes['Background'].inputs[0])
@lru_cache(None)
def paint(hexcode):
    m=b.data.materials.new(hexcode)
    m.use_nodes=True
    n=m.node_tree.nodes
    link=m.node_tree.links.new
    rgb=[(int(hexcode[i:i+2],16)/255)**2.2 for i in (0,2,4)]
    geo=n.new('ShaderNodeNewGeometry')
    dot=n.new('ShaderNodeVectorMath')
    dot.operation='DOT_PRODUCT'
    dot.inputs[1].default_value=(-.52,-.39,.84)
    link(geo.outputs['Normal'],dot.inputs[0])
    ramp=n.new('ShaderNodeValToRGB')
    a,c=ramp.color_ramp.elements
    a.color=(.32,.31,.53,1)
    c.color=(1.15,1.02,.88,1)
    link(dot.outputs['Value'],ramp.inputs[0])
    mul=n.new('ShaderNodeVectorMath')
    mul.operation='MULTIPLY'
    mul.inputs[1].default_value=(*rgb,)
    link(ramp.outputs[0],mul.inputs[0])
    emit=n.new('ShaderNodeEmission')
    link(mul.outputs[0],emit.inputs[0])
    link(emit.outputs[0],n['Material Output'].inputs[0])
    return m

def group(pos=(0,0,0),parent=None):
    obj=b.data.objects.new('Pivot',None)
    s.collection.objects.link(obj)
    obj.parent=parent
    obj.location=pos
    return obj

@lru_cache(None)
def mesh(size,color):
    b.ops.mesh.primitive_cube_add(size=1)
    o=b.context.object
    o.dimensions=size
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    bevel=o.modifiers.new('Soft edges','BEVEL')
    bevel.width=min(.085,min(size)*.15)
    bevel.segments=3
    b.ops.object.modifier_apply(modifier=bevel.name)
    o.data.materials.append(paint(color))
    data=o.data
    b.data.objects.remove(o,do_unlink=True)
    return data

def box(pos,size,color,parent=None):
    o=b.data.objects.new('Block',mesh(size,color))
    s.collection.objects.link(o)
    o.parent=parent
    o.location=pos
    return o

ink='231938'
cream='ffefd1'
orange='ff7036'
gold='ffcc43'
red='ff2350'
blue='14dcdd'
def island(x,w):
    box((x,0,-.28),(w,5,.56),'79ed95')
    box((x,0,-.86),(w-.2,4.8,.65),'cd6853')
    for i in range(int(w)):
        box((x-w/2+i+.5,0,-1.68),(.98,4.45,random.choice([1.4,2,3])),'804563')
    for i in range(24):
        xx=x+random.uniform(-w*.45,w*.45)
        y=random.choice([-1,1])*random.uniform(1.55,2.3)
        box((xx,y,.12),(.13,.13,.25),'29bf88')
        box((xx,y,.27),(.22,.22,.17),random.choice([gold,cream,'ff77aa']))
for x,w in [(-5,8),(2.75,3.5),(14.5,8)]:
    island(x,w)
for x in [-8,-5,13.7,16]:
    box((x,1.8,1.3),(.42,.45,2.6),'a04f52')
    for j in range(3):
        box((x+.24*j,1.8,2.4+j*.73),(2.5-j*.48,2-j*.31,1.2),['f64c74','ff8595','ffb19d'][j])
for i in range(25):
    x=random.randrange(-35,42)
    y=random.randrange(18,35)
    h=random.randrange(3,11)
    box((x,y,h/2-10),(4,4,h),random.choice(['bc9cdb','dfaede','ffbda2']))
    box((x,y,h-10),(4.3,4.3,.45),'ffd3ce')
for i in range(28):
    x=random.randrange(-30,36)
    y=random.randrange(7,24)
    z=random.randrange(4,14)
    box((x,y,z),(5,1,.55),cream)
    box((x+.4,y,z+.45),(2,1,.85),cream)
hero=group()
body=group((0,0,1),hero)
box((0,0,.46),(1,.64,1),blue,body)
box((0,.42,.39),(.83,.45,.88),orange,body)
box((0,0,.93),(1.08,.75,.21),red,body)
head=group((0,0,1.53),body)
box((0,0,0),(1.12,.98,1.07),'ffbc76',head)
box((0,0,.46),(1.25,1.08,.4),ink,head)
box((0,0,.69),(1.29,1.1,.43),gold,head)
box((0,-.52,.53),(1.32,.63,.13),orange,head)
mouth=box((0,-.502,-.18),(.23,.045,.055),ink,head)
eyes=[]
arms,legs=[],[]
for d in [-1,1]:
    eyes.append(box((d*.24,-.499,.01),(.105,.06,.22),ink,head))
    box((d*.385,-.496,-.13),(.17,.05,.07),'ff7255',head)
    box((d*.57,0,.06),(.19,.61,.63),ink,head)
    box((d*.68,0,.06),(.09,.43,.45),blue,head)
    box((d*.21,-.335,.54),(.075,.055,.45),cream,body)
    box((d*.36,-.339,.48),(.12,.064,.79),ink,body)
    arms.append([box((0,0,0),(.385,.385,.57),blue),box((0,0,0),(.34,.34,.48),blue),box((0,0,0),(.35,.36,.35),'ffbd80')])
    legs.append([box((0,0,0),(.41,.41,.55),'333164'),box((0,0,0),(.39,.39,.54),'292449'),group()])
    shoe=legs[-1][-1]
    box((.065,0,.17),(.69,.45,.29),red,shoe)
    box((.065,0,.065),(.72,.47,.13),cream,shoe)
    box((.18,0,.31),(.08,.4,.04),cream,shoe)
paws=[]
cat=group((9,0,0))
box((0,0,.47),(.78,.73,.88),orange,cat)
box((0,-.31,.44),(.55,.21,.58),cream,cat)
box((0,0,1.09),(1.07,.83,.8),orange,cat)
tail=group((.3,.29,.23),cat)
box((.34,0,0),(.8,.2,.2),orange,tail)
box((.67,0,.22),(.22,.21,.54),cream,tail)
for d in [-1,1]:
    box((d*.36,0,1.54),(.29,.52,.39),orange,cat)
    box((d*.36,-.27,1.54),(.15,.05,.2),'ff7490',cat)
    box((d*.22,-.42,1.14),(.13,.08,.21),ink,cat)
    box((d*.22,-.467,1.18),(.055,.02,.065),cream,cat)
    box((d*.09,-.43,.94),(.21,.12,.17),cream,cat)
    paws.append(box((d*.24,-.28,.13),(.32,.41,.26),cream,cat))
    box((d*.33,-.42,1.33),(.09,.035,.15),'bf4835',cat)
box((0,-.51,1.02),(.13,.07,.09),red,cat)
heart=group()
for j,row in enumerate(['0110110','1111111','1111111','0111110','0011100','0001000']):
    for i,p in enumerate(row):
        if p=='1': box(((i-3)*.15,0,(3-j)*.15),(.153,.18,.153),red,heart)
# Pressure plate, paired beacons and rising bridge
plate=group((3,0,0))
box((0,0,-.05),(1.8,2.25,.14),ink,plate)
box((0,0,.02),(1.66,2.12,.08),gold,plate)
lamps=[]
for x in (4.22,10.8):
    for y in (-1.28,1.28):
        box((x,y,.245),(.32,.32,.49),ink)
        lamps.append(box((x,y,.57),(.38,.38,.24),red))
        box((x,y,.74),(.41,.41,.12),ink)
bridge=[]
for i in range(12):
    g=group((4.75+i*.5,0,0))
    bridge.append(g)
    box((0,0,-.24),(.49,2.3,.43),ink,g)
    box((0,0,-.08),(.48,2.18,.16),['ff9945','ffb548'][i%2],g)
    for d in [-1,1]:
        box((0,d*1.07,.005),(.45,.115,.085),blue,g)
        box((0,d*.83,.01),(.09,.09,.03),ink,g)
# Late afternoon light and drifting leaves
b.ops.mesh.primitive_uv_sphere_add(radius=3.8,location=(17,39,6))
sun=b.context.object
light=paint('fff9c4')
emission=light.node_tree.nodes.get('Emission')
light.node_tree.links.remove(emission.inputs[0].links[0])
emission.inputs[0].default_value=(1.2,.94,.61,1)
sun.data.materials.append(light)
leaves=[]
for i in range(40):
    o=box((0,0,0),(.17,.06,.11),random.choice(['ff757b','ffb583','ffe6b0']))
    leaves.append((o,random.uniform(-13,20),random.uniform(.8,6),random.uniform(0,9)))
def shade():
    b.ops.mesh.primitive_uv_sphere_add(segments=24,ring_count=8)
    o=b.context.object
    o.data.materials.append(paint('348375'))
    return o
shadow,kitty=shade(),shade()
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.lens=43

def clamp(u):
    return min(1,max(0,u))
def ease(u):
    u=clamp(u)
    return u*u*(3-2*u)
def arc(u):
    u=clamp(u)
    return 4*u*(1-u)
def bone(obj,a,b):
    obj.location=(a+b)/2
    obj.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
    obj.dimensions.z=(b-a).length+.09
def limb(parts,a,b,pole,length):
    axis=(b-a).normalized()
    normal=(pole-axis*axis.dot(pole)).normalized()
    joint=(a+b)/2+normal*max(0,length**2-(a-b).length_squared/4)**.5
    bone(parts[0],a,joint)
    bone(parts[1],joint,b)

def runner(t):
    # 0.4 s acceleration, constant speed through the gap, then braking
    u=max(0,t-5)
    if u<.4: return -6.6+3.75*u*u
    if u<3.2: return -6+3*(u-.4)
    return 3-.6*(1-clamp((u-3.2)/.4))**2

def foot(t,i):
    # Each interval is a swing. Between intervals the sole stays planted.
    moves=[[(5.02,5.38,-6),(5.62,5.98,-4.2),(6.22,6.58,-2.4),
            (6.78,8,1.84),(8.25,8.61,3)],
           [(5.32,5.68,-5.1),(5.92,6.28,-3.3),(6.52,6.8,-1.85),
            (6.8,8.29,2.85),(8.62,8.87,3)]]
    x=-6.6
    for a,b,end in moves[i]:
        if t<a: break
        if t<b:
            u=(t-a)/(b-a)
            if b-a>1:
                return runner(t)+(.62 if i==0 else -.62)*sin(pi*u)+(x-runner(a))*(1-u)+(end-runner(b))*u,.36*arc(u)
            return x+(end-x)*ease(u),.28*arc(u)
        x=end
    return x,0

def pose(t):
    e=lambda a,b:ease((t-a)/(b-a))
    x=runner(t)
    air=1.82*arc((t-6.8)/1.2)
    run=e(5,5.45)-e(8.15,8.68)
    reach=e(15.5,17.25)
    catch=e(18.1,18.5)
    hug=e(18.5,19.45)
    turn=e(19.6,21.6)
    yaw=1.48-.99*turn
    front=Vector((sin(yaw),-cos(yaw),0))
    side=Vector((cos(yaw),sin(yaw),0))
    up=Vector((0,0,1))
    pressure=e(8.29,8.53)
    plate.location.z=.07*(1-pressure)
    floor=.13-.07*pressure
    dip=.22*(e(6.45,6.71)-e(6.71,6.83))+.32*(e(7.96,8.12)-e(8.12,8.44))
    dip+=.34*(e(15.5,17)-hug)+.14*(e(18.34,18.56)-e(18.56,19))
    stride=sin((t-5.4)*pi/.3)
    hip=Vector((x,0,1.1+air-dip+.045*run*cos((t-5.4)*2*pi/.3)+floor*e(8.07,8.33)))
    hero.location=hip
    hero.rotation_euler.z=yaw
    body.location=(0,0,0)
    body.rotation_euler.x=.15*run+.11*(reach-hug)+.018*sin(4*t)
    head.rotation_euler.z=-.47+.38*run+.22*reach-.18*turn
    head.rotation_euler.x=.17*(e(3.75,4.22)-e(4.6,5))+.4*(e(8.5,9)-e(9.6,10.15))+.27*reach
    for eye in eyes:
        eye.scale.z=1-.95*sum(arc((t-a)/.15) for a in (4.33,9.35,15,20.4,22.7))
    mouth.scale.x=1+.58*hug
    for i,d in enumerate((-1,1)):
        fx,fz=foot(t,i)
        sole=Vector((fx,0,fz+air+(floor if fx>2.1 else 0)))+side*(.255*d)
        shoe=legs[i][2]
        shoe.location=sole
        shoe.rotation_euler.z=yaw-pi/2
        limb(legs[i],hip+side*(.255*d),sole+up*.22,front,.47)
        pivot=hip+side*(.68*d)+up*.81+front*(.13*run+.08*(reach-hug))
        swing=-.61*stride*run*d*(1-min(1,air*2))
        swing+=.6*d*min(1,air)
        hand=pivot+front*(.12+swing)-up*(.93-.6*swing*swing)
        cradle=hip+front*(.96-.2*catch)+side*(.36*d+.20*hug)+up*(.51-.12*catch-.20*hug)
        hand=hand.lerp(cradle,reach)
        arms[i][2].location=hand
        arms[i][2].rotation_euler.z=yaw
        limb(arms[i],pivot,hand,-up+side*(d*.46)-front*.4,.54)
    shadow.location=(x,0,.012+(floor if x>2.1 else 0))
    shadow.scale=(.56,.55,.009)
    shadow.hide_render=(-1.43<x<1.47)
    for i,g in enumerate(bridge):
        u=e(9.8+.27*i,10.6+.27*i)
        g.location.z=-12*(1-u)**2
        g.rotation_euler.y=.04*sin(pi*u)
    for i,lamp in enumerate(lamps):
        lamp.data.materials[0]=paint('50ffcc' if t>13.58 else 'ff3040')
    # A short anticipation, then four bounds and a jump into both hands.
    u=clamp((t-14.7)/3)
    phase=(4*u)%1
    take=clamp((t-17.7)/.8)
    start=Vector((11.9-6.45*u,0,.21*arc(phase)))
    nest=hip+front*(.96-.2*catch)+side*(.20*hug)+up*(.55-.12*catch-.19*hug)
    cat.location=start.lerp(nest,take)+up*(.8*arc(take))
    cat.rotation_euler.z=-.5-1.03*e(14.32,14.77)+1.68*e(18.4,20.65)
    cat.scale=(.81,.81,.81-.11*(e(14.12,14.5)-e(14.5,14.78))-.08*arc((t-17.5)/.25))
    for i,paw in enumerate(paws):
        paw.location.y=-.28+.23*sin(phase*2*pi+i*pi)*sin(phase*pi)
        paw.location.z=.13+.12*arc(phase)
    tail.rotation_euler.y=-.63+.34*sin(5*t)
    kitty.location=(cat.location.x,0,.011)
    kitty.scale=(.58,.38,.008)
    kitty.hide_render=t>17.92
    heart.location=hip+side*1.13+up*(2.18+.074*sin(t*5))
    heart.scale=(.001+.68*e(21.1,21.48)+.13*arc((t-21.3)/.55),)*3
    for o,a,y,z in leaves:
        o.location=((a+t*.56+13)%33-13,y,(z-t*.49)%9-1)
        o.rotation_euler=(t+a,2*t+y,t)
    if t<1.7:
        eye=(10.55,-5.1+e(0,1.7)*.55,1.8); target=(11.85,0,.76)
    elif t<3.65:
        eye=(4,-31+3*e(1.7,3.65),8); target=(3,0,1)
    elif t<5:
        eye=(-2.7,-4.3+e(3,5),2.66); target=(-6.23,0,2.55)
    elif t<8.13:
        eye=(x+2.1,-12-2*e(5,6.4),3.58); target=(x+.84,0,1.58+.61*air)
    elif t<9.76:
        eye=(5,-5,2.5); target=(3,0,.76)
    elif t<13.95:
        eye=(5+3*e(10,14),-16,6.6); target=(7.41,0,.04)
    elif t<15.4:
        eye=(cat.location.x-.95,-4.9,2.1); target=(cat.location.x-.28,0,.8)
    elif t<18.7:
        eye=(cat.location.x-2,-10.7,2.65); target=(cat.location.x-1,0,1.3)
    else:
        eye=(9-4.9*e(18.7,23.9),-7.85,2.85); target=(3.36,-.22,2.14)
    cam.location=eye
    cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
for f in map(int,os.getenv('TEST',','.join(map(str,range(int(os.getenv('START','1')),int(os.getenv('END','576'))+1)))).split(',')):
    pose((f-1)/24)
    s.render.filepath=os.environ['FRAMES']+'/%04d.png'%f
    b.ops.render.render(write_still=True)
