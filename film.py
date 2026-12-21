import bpy as b, os, random
from math import sin, cos, pi
from mathutils import Vector
from functools import lru_cache
random.seed(404)
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=3
s.cycles.use_denoising=False
s.cycles.max_bounces=0
s.render.resolution_x,s.render.resolution_y=960,540
s.render.resolution_percentage=int(os.getenv('SIZE','100'))
s.render.fps=24
s.view_settings.view_transform='Standard'
s.render.filepath=os.environ['FRAMES']+'/'
s.world=b.data.worlds.new('Peach')
s.world.color=(1,.55,.39)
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
    dot.inputs[1].default_value=(-.46,-.22,.86)
    link(geo.outputs['Normal'],dot.inputs[0])
    ramp=n.new('ShaderNodeValToRGB')
    a,c=ramp.color_ramp.elements
    a.color=(.51,.49,.65,1)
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
    for i in range(w):
        box((x-w/2+i+.5,0,-1.68),(.98,4.45,random.choice([1.4,2,3])),'804563')
    for i in range(24):
        xx=x+random.uniform(-w*.45,w*.45)
        y=random.choice([-1,1])*random.uniform(1.55,2.3)
        box((xx,y,.12),(.13,.13,.25),'29bf88')
        box((xx,y,.27),(.22,.22,.17),random.choice([gold,cream,'ff77aa']))
for x,w in [(-5,8),(3,3),(11,8)]:
    island(x,w)
for x in [-7,-4,11,13]:
    box((x,1.8,1.3),(.42,.45,2.6),'a04f52')
    for j in range(3):
        box((x+.24*j,1.8,2.4+j*.73),(2.5-j*.48,2-j*.31,1.2),['f64c74','ff8595','ffb19d'][j])
for i in range(25):
    x=random.randrange(-35,42)
    y=random.randrange(10,29)
    h=random.randrange(4,15)
    box((x,y,h/2-10),(4,4,h),random.choice(['c397dd','e2aded','ffadad']))
    box((x,y,h-10),(4.3,4.3,.45),'ffd3ce')
for i in range(28):
    x=random.randrange(-30,36)
    y=random.randrange(7,24)
    z=random.randrange(3,14)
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
box((0,-.502,-.18),(.23,.045,.055),ink,head)
arms,legs=[],[]
for d in [-1,1]:
    box((d*.24,-.499,.01),(.095,.06,.19),ink,head)
    box((d*.385,-.496,-.13),(.17,.05,.07),'ff7255',head)
    box((d*.57,0,.06),(.19,.61,.63),ink,head)
    box((d*.68,0,.06),(.09,.43,.45),blue,head)
    arm=group((d*.72,0,.82),body)
    arms.append(arm)
    box((0,0,-.29),(.39,.6,.81),blue,arm)
    box((0,0,-.81),(.37,.52,.35),'ffbc76',arm)
    leg=group((d*.26,0,.05),body)
    legs.append(leg)
    box((0,0,-.42),(.46,.56,.86),'343366',leg)
    box((0,-.09,-.87),(.49,.79,.33),red,leg)
    box((0,-.09,-.99),(.5,.8,.13),cream,leg)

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
    box((d*.24,-.28,.13),(.32,.41,.26),cream,cat)
box((0,-.51,1.02),(.13,.07,.09),red,cat)
heart=group()
for j,row in enumerate(['0110110','1111111','1111111','0111110','0011100','0001000']):
    for i,p in enumerate(row):
        if p=='1': box(((i-3)*.15,0,(3-j)*.15),(.153,.18,.153),red,heart)
shadow=box((0,0,.011),(1.5,.84,.02),'458780')
box((9,0,.011),(1.3,.92,.02),'458780')
b.ops.object.camera_add()
cam=s.camera=b.context.object
cam.data.lens=45
def progress(t,a,b):
    return min(1,max(0,(t-a)/(b-a)))
def pose(t):
    p=lambda a,b:progress(t,a,b)
    run=p(3,9)
    x=-6+13.8*run
    jump=sum(2.3*4*u*(1-u) for u in (p(4.9,6.5),p(7.35,8.9)))
    step=sin(t*14) if 3<t<9 else 0
    hero.location=(x,0,jump)
    shadow.location.x=x
    shadow.hide_render=(-1<x<1.5 or 4.5<x<7)
    hero.rotation_euler.z=.4+1.04*p(2,3)-1.14*p(9,10)
    body.location.z=1+.12*abs(step)+.035*sin(t*5)-.3*sin(pi*p(8.9,9.35))
    head.rotation_euler.x=-.25*p(9,10)+.19*p(10,11)
    for i,d in enumerate([-1,1]):
        legs[i].rotation_euler.x=d*(step*.86 if jump<.1 else .74)
        arms[i].rotation_euler.x=-d*step*.85-(1.48 if d==1 else .24)*p(9.5,10.5)
        arms[i].rotation_euler.y=-d*(.14+min(1,jump)*1.38)
    lift=p(10,10.85)
    cat.location=(9-.33*lift,-.86*lift,.91*lift+sin(pi*lift)*.6+.075*abs(sin(4*t)))
    cat.rotation_euler.z=-.52+.73*lift
    tail.rotation_euler.y=-.5+.62*sin(t*6)
    heart.location=(9.14,-.42,3.08+.16*sin(4*t))
    heart.scale=(.001+p(10.8,11.15),)*3
    if t<2:
        eye=(7,-5+t*.65,1.7); target=(9,0,.91)
    elif t<3:
        eye=(-4,-5.5,2.65); target=(-6,0,2.4)
    elif t<9.5:
        eye=(x+3,-14+1*sin(t*1.7),4.4); target=(x+1,0,1.68+jump*.62)
    else:
        eye=(6.4+t*.17,-10.6+p(9.5,14)*1.25,2.9); target=(8.15,0,1.82)
    cam.location=eye
    cam.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
for f in map(int,os.getenv('TEST',','.join(map(str,range(int(os.getenv('START','1')),int(os.getenv('END','336'))+1)))).split(',')):
    pose((f-1)/24)
    s.render.filepath=os.environ['FRAMES']+'/%04d.png'%f
    b.ops.render.render(write_still=True)
