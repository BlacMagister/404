#include <bits/stdc++.h>
using namespace std;
using U=unsigned char;
struct RGB {U r,g,b;};
struct Col{
    float r,g,b;
    Col(float a,float m,float c):r(a),g(m),b(c){}
    Col(int c):r(c>>16),g((c>>8)&255),b(c&255){}
    Col(RGB a):r(a.r),g(a.g),b(a.b){}
    Col operator*(float f)const{return {r*f,g*f,b*f};}
    Col operator+(Col c)const{return {r+c.r,g+c.g,b+c.b};}
    RGB px()const{return {U(clamp(r,0.f,255.f)),U(clamp(g,0.f,255.f)),U(clamp(b,0.f,255.f))};}
};
float sat(float f){return clamp(f,0.f,1.f);}
float smooth(float u){u=sat(u);return u*u*(3-2*u);}
float t,scalePx,zoom,cx,cy;
int W,H;
float e(float a,float b){return smooth((t-a)/(b-a));}
float p(float a,float b,float w=.3){return e(a,a+w)-e(b-w,b);}
float hump(float a,float b){float u=sat((t-a)/(b-a));return 4*u*(1-u);}
float lerp1(float a,float b,float k){return a+(b-a)*k;}
const float pi=3.14159265f;
float noise(unsigned i){i^=i>>16;i*=0x7feb352d;i^=i>>15;i*=0x846ca68b;i^=i>>16;return float(i&65535)/65536;}
RGB bg[2080][4800],tabletop[2048][2048];
vector<RGB> buf;vector<float> depth;
struct Label{int w,h;vector<U> map;};
Label labels[20];
float X(float x){return (960+(x-cx)*zoom)*scalePx;}
float Y(float y){return (540+(y-cy)*zoom)*scalePx;}
void over(int i,Col c,float alpha){buf[i]=(Col(buf[i])*(1-alpha)+c*alpha).px();}
void glow(float x,float y,float rx,float ry,Col c,float opacity,float power=1){
    x=X(x);y=Y(y);rx*=zoom*scalePx;ry*=zoom*scalePx;
    for(int j=max(0,int(y-ry));j<min(H,int(y+ry+1));j++){
        float v=(j-y)/ry;
        for(int k=max(0,int(x-rx));k<min(W,int(x+rx+1));k++){
            float u=(k-x)/rx,s=1-u*u-v*v;
            if(s>0)over(j*W+k,c,opacity*(power==1?s:power==2?s*s:sat(s*13)));
        }
    }
}
void background(){
    float factor=1/(zoom*scalePx);
    for(int y=0;y<H;y++){
        float h=(y-H*.5f)*factor+cy;
        float waves=smooth((h-519)/90)*(1.9*sin(h*.27+t*2.2)+1.45*sin(h*.11-t*1.4));
        int sy=clamp(int(1250+(h-472)*1.36+waves),0,2079);
        float base=1-.00000026*(h-500)*(h-500);
        float dy=(h-734)/346;
        for(int x=0;x<W;x++){
            float w=(x-W*.5f)*factor+cx;
            float vig=base-.00000013f*(w-960)*(w-960);
            Col c(0);
            if(h<734){
                int sx=clamp(int(3010+(w-960)*1.55f+(cx-960)*-.85f),0,4799);
                RGB a=bg[sy][sx];
                c=Col(1.18f*a.r+10,1.035f*a.g-7,.97f*a.b+3);
            }else{
                int u=int((w-960)*1.1/(.65+dy*.61)+4096)&2047;
                int v=int(2030*dy/(.54+dy*.46))&2047;
                RGB a=tabletop[v][u];
                float l=sat(1-abs(w-960)/830)*(.9f-dy*.52f);
                c=Col(a.r*1.5f+34,a.g*1.75f+17,a.b*1.9f+18)+Col(145,91,46)*(l*(.57f+a.r*.006f));
                if(v%414<5)c=c*.61;
            }
            buf[y*W+x]=(c*vig).px();
        }
    }
    glow(965,461,388,321,0xffbe65,.36,2);
    for(int i=0;i<55;i++){
        float x=822+noise(i*57)*279,y=511+noise(17+i)*214;
        glow(x+6*sin(t*1.6+i),y+2*cos(t+i),4+noise(i)*15,2+noise(i)*6,0xfff8cf,.43+.28*sin(3*t+i),1);
    }
    // Cable, brass sockets and softly defocused glass bulbs.
    for(int k=0;k<W;k++){
        float x=(k-W*.5f)*factor+cx;
        float y=Y(4+107*sin(.0025*x+.32));
        for(int j=max(0,int(y-5*scalePx));j<min(H,int(y+5*scalePx));j++)
            over(j*W+k,0x493342,.45*sat(1-abs(j-y)/(5*scalePx)));
    }
    for(int i=0;i<25;i++){
        float x=-204+99*i,y=19+107*sin(.0025*x+.32);
        float a=.92+.08*sin(3*t+6*i);
        glow(x,y-12,12,11,0x603437,.85,3);
        glow(x,y,69,69,0xffaa44,.45*a,2);
        glow(x,y,19,19,0xffedb2,.84*a,3);
        glow(x,y,13,13,0xffffed,.88*a);
    }
}
// Orthographic ellipsoids. Intersections give exact normals for the key, rim and fill.
enum Finish{FELT,GLASS,SILK,PLAIN};
void ball(float x,float y,float z,float rx,float ry,float rz,Col c,float angle=0,Finish finish=FELT){
    if(rx<.2||ry<.2||rz<.1)return;
    float s=sin(angle),a=cos(angle),f=scalePx*zoom;
    float dx=f*hypot(rx*a,ry*s),dy=f*hypot(ry*a,rx*s);
    float bx=X(x),by=Y(y);
    float irx=1/rx,iry=1/ry,irz=1/rz;
    int x0=max(0,int(bx-dx-1)),x1=min(W,int(bx+dx+2));
    for(int j=max(0,int(by-dy-1));j<min(H,int(by+dy+2));j++){
        float v=(j-by)/f;
        for(int k=x0;k<x1;k++){
            float u=(k-bx)/f;
            float h=(u*a+v*s)*irx,l=(v*a-u*s)*iry;
            float q=1-h*h-l*l;
            if(q<=0)continue;
            float m=sqrt(q),zz=z+m*rz;
            int i=j*W+k;if(zz<=depth[i])continue;
            depth[i]=zz;
            float nx=h*irx*a-l*iry*s,ny=h*irx*s+l*iry*a,nz=m*irz;
            float inv=1/sqrt(nx*nx+ny*ny+nz*nz);
            nx*=inv;ny*=inv;nz*=inv;
            float sun=((x<960?.77f:-.77f)*nx-.63f*ny);
            float key=sat(.44f-.38f*nx-.53f*ny+.3f*nz);
            float rim=sat((sun-.46f)*2.1f)*sat(1.25f-1.66f*nz);
            float light=.60f+.45f*key-.065f*ny;
            float spec=sat(-.38f*nx-.52f*ny+.765f*nz);
            spec*=spec;spec*=spec;spec*=spec;spec*=spec;
            float tex=finish==FELT?(noise(unsigned((u+900)*1.9)*731+unsigned((v+800)*1.9)*9109)-.5f)*.072f:0;
            float fresnel=(1-nz)*(1-nz);
            Col result=c*(light+tex)+Col(112,66,28)*rim+Col(16,9,10)*(1-key);
            if(finish==FELT)result=result+Col(47,31,22)*fresnel;
            if(finish==GLASS) result=c*(.69f+key*.25f)+Col(118,99,105)*(spec*spec*.8f+(.23f*(1-nz)));
            if(finish==SILK)result=result+Col(48,30,17)*spec;
            if(finish==PLAIN)result=c;
            buf[i]=result.px();
        }
    }
    // Short, tapered plush fibres grow in local coordinates. Their seed
    // travels with the object rather than crawling in screen space.
    if(finish==FELT && rx>29 && ry>40 && f>.42){
        int count=int(rx*ry*1.38);
        for(int n=0;n<count;n++){
            float h=2*noise(5*n+11)-1,l=2*noise(5*n+12)-1;
            float q=1-h*h-l*l;
            if(q<0)continue;
            float m=sqrt(q),zz=z+m*rz;
            float sx=bx+(rx*h*a-ry*l*s)*f,sy=by+(rx*h*s+ry*l*a)*f;
            float len=f*(1.2+noise(5*n+13)*3.4);
            float ux=h+.44f*(noise(5*n+14)-.5f);
            float uy=l+.28f+.56f*(noise(5*n+15)-.5f);
            float dx=ux*a-uy*s,dy=ux*s+uy*a;
            float lum=.77-.17*l-.06*h+.32*noise(n*13+19);
            Col thread=c*lum+Col(82,55,26)*(1-m);
            for(int j=0;j<len;j++){
                int ix=sx+j*dx,iy=sy+j*dy;
                if(unsigned(ix)>=unsigned(W)||unsigned(iy)>=unsigned(H))continue;
                int index=iy*W+ix;
                if(depth[index]>zz+3||depth[index]<z-3)continue;
                over(index,thread,.34f*(1-j/len));
            }
        }
    }
}
void heart(float x,float y,float z,float s,Col color){
    if(s<1)return;
    for(int d:{-1,1})ball(x+d*s*.28,y,z,s*.47,s*.76,s*.35,color,.69*d,SILK);
}
void label(int n,float x,float y,float alpha,float size=1,Col color=0xfff8e8,bool outline=true){
    if(alpha<=0)return;
    Label &l=labels[n];
    float f=scalePx*.5*size;
    int w=l.w*f,h=l.h*f,left=x*scalePx-w*.5,top=y*scalePx-h*.5;
    for(int pass=outline?0:1;pass<2;pass++)
    for(int j=0;j<h;j++){
        int py=top+j+(pass?0:int(4*scalePx));if(py<0||py>=H)continue;
        for(int k=0;k<w;k++){
            int px=left+k;if(px<0||px>=W)continue;
            float a=l.map[int(j/f)*l.w+int(k/f)]/255.f;
            if(a>0)over(py*W+px,pass?color:Col(0x602238),alpha*a*(pass?1:.58f));
        }
    }
}
const int honey=0xffd042,cream=0xfff5e3,red=0xf22d56,orange=0xff812d,brown=0x361a22;
const float shutters[]={16,29,53,74};
struct Duck {
    int d;
    float x,y,hx,hy,turn,lean,blink,happy,flap,blush,gaze,down,wide,beak;
    float foot[2],height[2];
};
float swing(float a,float b){float u=sat((t-a)/(b-a));return sin(pi*u)*sin(pi*u);}
float bounce(float a,float freq,float decay){
    float u=max(0.f,t-a);return sin(u*freq)*exp(-decay*u);
}
float gust(){
    return p(39.4,42,.85)+p(42.35,44.45,.72)*.78+p(44.6,46.7,.64);
}
float leap(){
    float u=sat((t-44.9)/.72);
    return 125*4*u*(1-u);
}
float laughter(int d){
    float start=d>0?59.2:57.25;
    return p(start,63.6,.8)*(.55+.45*sin((t-start)*13+sin(t*4)));
}
// A foot moves only during its own swing. Its world-space target is fixed
// throughout the next step, including the last half-step into a standing pose.
Duck actor(int d){
    Duck a{};a.d=d;
    bool boy=d==1;
    float home=960-d*308;
    float start=boy?4.45:5.9;
    float walk=0,rock=0;
    auto steps=[&](float at,int count,float duration,float length){
        float u=clamp((t-at)/duration,0.f,float(count));
        for(int i=0;i<count;i++){
            float phase=sat(u-i);
            float lift=sin(pi*phase);
            int k=i%2;
            a.foot[k]+=length*(i==0||i==count-1?1:2)*smooth(phase);
            a.height[k]+=lift*lift*41;
            rock+=(k?1:-1)*lift;
            walk+=lift*lift;
        }
    };
    steps(start,15,.328,950.f/14);
    // Run after the bow, then return to the marks for the portrait.
    float direction=boy?-1:1;
    steps(boy?42.72:43.06,7,.285,64*direction);
    steps(boy?47.49:47.18,7,.34,-64*direction);
    steps(64.25,3,.48,48);
    float base=home-950*d;
    a.x=base+d*(a.foot[0]+a.foot[1])*.5;
    for(int k=0;k<2;k++)a.foot[k]=base+d*a.foot[k]+(k?65:-65);
    float glance=boy?p(9.45,12.34,.63)+p(21.6,24.4,.6)+p(33,35.7,.55):p(10,12.35,.47)+p(20.45,24,.52)+p(33.7,36.1,.6);
    float surprise=p(41.4,42.94,.44)+p(45.5,47.4,.52)+p(52.52,54.1,.44);
    float laugh=laughter(d);
    float cuddle=e(68.2,70.2);
    float lookUp=p(40,41.25,.38)+p(44.86,47.4,.54)+p(56.5,59.35,.48);
    float shy=boy?p(20.9,23,.52)+p(56.5,59,.53):p(33.5,36,.64);
    float flinch=0,focus=0,down=0;
    for(float f:shutters){
        flinch+=bounce(f,15,4);
        focus+=p(f-3.25,f+.12,.48);
        down+=p(f+.32,f+4.72,.48);
    }
    float breath=sin(2.75*t+(boy?0:1.6));
    a.y=848-16*walk-13*laugh+5*breath+7*flinch+11*shy-7*focus;
    float side=glance+p(56.6,67.1,1)+p(77.6,83.9,1);
    a.turn=.53*side+.46*e(64,66)*(1-e(67,69))+.51*p(start,start+5.2,.65);
    a.turn=min(.72f,a.turn+.35f*p(69.5,72.95,.65));
    a.gaze=d*(16*(p(9.08,10.3,.23)+p(20.28,21.95,.21)+p(33,34.35,.21)+p(56.5,58.3,.25)+p(63.5,65,.32))+9*side);
    a.down=13*down-27*lookUp+6*shy;
    a.lean=.081*rock+.11*shy+.12*glance+.16*cuddle+.19*laugh+d*(.18*gust()-.13*bounce(46.2,9,2.6));
    a.lean+=.035*sin(2.4*t+d)+.082*flinch+.16*swing(66.6,67.65);
    a.hx=a.x+d*(16*a.turn+16*cuddle+7*rock-21*shy)+40*d*a.lean-24*gust();
    a.hy=a.y-344+4*sin(2.75*t+d*.6-.5)+20*down+18*shy-17*lookUp-14*laugh-12*surprise;
    a.hy+=5*d*cuddle+6*bounce(start+4.85,14,3);
    for(float at:{7.3f,10.7f,12.53f,20.8f,22.7f,24.4f,30.1f,33.65f,36.4f,40.52f,54.8f,57.25f,63.6f,66.25f,77.85f,80.1f,83.5f,89.1f})
        a.blink=max(a.blink,swing(at+(boy?0:.36),at+(boy?.216:.57)));
    a.blink=max(a.blink,boy?p(15.85,16.19,.12):p(28.85,29.2,.12));
    a.happy=sat(p(start+2.5,start+4.4,.5)+p(boy?59.3:57.35,63.5,.55)+p(boy?72.72:71.41,77.2,.56)+p(79.15,84.9,.75));
    a.wide=sat((boy?p(25.3,29.8,.69):0)+p(37,53.6,.8));
    a.flap=rock*.35+sin(13*t)*laugh*.4;
    a.blush=.23+.65*shy+.66*cuddle;
    a.beak=.87*laugh+.94*surprise+.3*flinch+.41*swing(21,21.6);
    float chase=p(43.09,45.4,.44);
    float runBack=p(47.1,50.12,.62);
    float duckDown=boy?swing(42.05,43.15):swing(43,44);
    float land=boy?swing(45.62,46.04):0;
    float crouch=boy?swing(44.58,44.97):0;
    float jump=boy?leap():0;
    float shift=38*crouch+32*land+37*duckDown-jump;
    a.height[0]+=jump;a.height[1]+=jump;
    a.y+=shift;
    a.hy+=shift+12*(crouch+duckDown)+8*bounce(45.72,17,4);
    float follow=p(40.2,43.12,.53);
    a.turn+=.53*follow+d*(-.52*chase+.5*runBack)+.34*p(46.3,47.62,.46);
    a.down+=18*p(41.45,44.82,.62);
    a.hy+=19*p(41.45,44.82,.62);
    a.gaze+=d*11*follow-13*chase+12*runBack;
    a.lean+=.32*duckDown+d*(.12*chase-.1*runBack);
    a.hx+=d*54*duckDown-24*chase+15*runBack;
    a.wide-=.60*p(41.54,44.88,.53);
    a.blink=max(a.blink,max(swing(44.6,44.85),swing(45.54,45.96)));
    if(!boy)a.happy+=p(46.1,47.8,.6);
    return a;
}
void duck(Duck a){
    int d=a.d;
    bool boy=d==1;
    float x=a.x,y=a.y,hx=a.hx,hy=a.hy;
    Col main=boy?honey:cream,wing=boy?0xffb51b:0xffe5c9;
    float floating=boy?leap()/125.f:0;
    glow(x-d*65,905,253,85,0x461125,.29-.13*floating,2);
    glow(x,875,225,52,0x300f1d,.59-.36*floating,2);
    for(int k=0;k<2;k++){
        glow(a.foot[k],879,82,13,0x1a0613,.72-.012*a.height[k],2);
        ball(a.foot[k],857-a.height[k],33,62,25,33,orange,d*a.height[k]*.004,SILK);
    }
    float stretch=848-y-(boy?leap():0);
    ball(x,y-135+stretch*.48,0,158-stretch*.12,155+stretch*.5,130,main);
    ball(x+d*15,y-118+stretch*.43,51,122,122+stretch*.43,92,boy?0xffe497:0xfffbeb);
    if(boy){
        float scarf=gust()*(1+.19*sin(t*17))+.11*a.flap;
        ball(x,y-218,123,144,41,49,0xb61544,-.02);
        ball(x-86-48*scarf,y-161-59*scarf,155,30,88,26,red,.34+scarf);
        ball(x-106-83*scarf,y-103-130*scarf,176,29,9,8,0xffb79e,.34+scarf);
        ball(x,y-225,151,151,39,40,red);
    }
    float angle=d*a.lean;
    auto piece=[&](float u,float v,float z,float w,float h,float r,Col c,float roll=0,Finish mat=FELT){
        ball(hx+u*cos(angle)-v*sin(angle),hy+v*cos(angle)+u*sin(angle),z,w,h,r,c,roll+angle,mat);
    };
    glow(hx,hy+153,151,67,0x582035,.32,2);
    piece(0,0,66,192,174,155,main);
    piece(-d*21,-164,70,21,46,24,main,-d*.74-.37*gust());
    piece(d*6,-163,67,16,35,22,main,d*.39-.35*gust());
    float look=d*a.turn*116;
    for(int k:{-1,1}){
        float xx=look+k*(80-34*abs(a.turn))+a.gaze,yy=-4+a.down;
        float cheek=clamp(xx+k*21,-147.f,147.f);
        piece(cheek,39+a.down*.28,219,29-8*abs(a.turn),15+5*a.blush,7,a.blush>.7?0xff6975:0xff9081,.13*k);
        float close=max(a.blink,a.happy);
        float h=(27+a.wide*11)*(1-close);
        if(h>1){
            piece(xx,yy,235,20+4*a.wide,h,13,brown,0,GLASS);
            float shine=min(1.f,h/17);
            piece(xx+1,yy+h*.46,248,10*shine,4*shine,1,0x8c4930,.05,GLASS);
            piece(xx-6,yy-h*.38,250,6*shine,6*shine,3,0xfff9dd,0,PLAIN);
            piece(xx+6,yy+h*.33,250,2.7*shine,2.7*shine,2,0xffdab7,0,PLAIN);
        }
        if(close>.46)for(int j=-9;j<=9;j++){
            float pen=4.1*smooth((close-.46)/.54);
            piece(xx+2.1*j,yy+a.happy*(.137*j*j-5),252,pen,pen,3,brown);
        }
        float brow=p(20.8,23.3,.43)+p(33.72,36.6,.4)+p(41.8,59.1,.52);
        if(brow>.05)piece(xx,yy-52-10*a.wide,230,18*brow,4*brow,5,boy?0xb86532:0xa45847,k*.29);
    }
    float gape=a.beak;
    float by=a.down*.59;
    piece(look,39+by,239,43,12+16*gape,26,0x942437,0,SILK);
    piece(look,47+15*gape+by,247,39,13,27,0xff7627,0,SILK);
    piece(look,29-7*gape+by,248,49,18,39,0xff9825,0,SILK);
    piece(look-12,23-7*gape+by,286,9,3,3,0xffd875,0,SILK);
    for(int k:{-1,1}){
        float raise=(boy?p(25.1,30,.73):0)+p(37+.18*k,40.43,.68);
        float wave=(k==-d)*(p(10,12,.46)+p(56.8,59.6,.58));
        float hold=(k==d)*e(66,68);
        float dive=(boy&&k==1)?swing(42.05,43.15):0;
        float jumpWing=boy?p(44.72,46.24,.46):.63*p(44.97,46.5,.5);
        float theta=.32+a.flap+raise*2.74+wave*(1.95+.32*sin(12*t))+.39*hold+.36*dive+1.42*jumpWing;
        float sx=x+k*(118-29*hold),sy=y-197+38*dive;
        float wx=sx+k*82*sin(theta)+k*13*raise,wy=sy+82*cos(theta);
        ball(wx,wy,194+104*raise+hold*80+168*dive,45,111,43,wing,-k*theta);
    }
}
void ribbon(Duck a,Duck b){
    float u=e(40.1,42.14);
    float x0=b.hx+99*cos(b.lean)-142*sin(b.lean);
    float y0=b.hy-142*cos(b.lean)-99*sin(b.lean);
    float x=lerp1(x0,862,u),y=lerp1(y0,911,u)-238*sin(u*pi);
    float roll=lerp1(-b.lean,.08,u)+u*2*pi+.18*gust()*sin(10*t);
    if(t>=42.14){
        float slide=e(42.28,44.52);
        x=862-759*slide;
        y=911-abs(51*bounce(42.14,16,4))-20*sin(slide*pi);
        roll=.08+.14*sin(slide*14)+.22*bounce(42.14,16,4);
    }
    if(t>=44.74){
        // A vertical eddy at the edge of the table carries the ribbon up.
        float lift=e(44.74,45.52),settle=e(45.52,46.22);
        float destX=a.hx-93*cos(a.lean)+142*sin(a.lean);
        float destY=a.hy-142*cos(a.lean)-93*sin(a.lean);
        x=lerp1(103-53*sin(pi*lift),destX,e(44.74,46.22));
        y=lerp1(911,169,lift)+(destY-169)*settle;
        roll=lerp1(.08,a.lean,settle)+2*pi*lift+.33*bounce(46.22,15,4);
    }
    float z=278+124*p(40.2,45.7,.48);
    glow(x,943,112,15,0x46112a,.36*smooth((y-652)/194),2);
    for(int k:{-1,1}){
        ball(x+36*k*cos(roll),y+36*k*sin(roll),z,47,36,24,red,k*.36+roll,SILK);
        ball(x+43*k*cos(roll),y+43*k*sin(roll),z+22,23,9,8,0xcb1345,k*.2+roll);
    }
    ball(x,y,z+27,23,27,26,0xff6282,0,SILK);
}
vector<RGB> photos[4];
void scene(){
    fill(depth.begin(),depth.end(),-1000);
    Duck a=actor(1),b=actor(-1);
    background();
    for(int i=0;i<33;i++){
        float u=fmod(t*.058f+noise(i*17+19)+e(39,47)*1.44f,1.f);
        float x=2070-2250*u;
        float y=40+noise(i*17+7)*663+100*sin(u*5+i);
        if(i%5==0||gust()>.001){
            float size=i%5==0?1:gust();
            ball(x,y,-66,12*size,(3+4*abs(sin(t*4+i)))*size,4,0xffb2a4,t*3+i,SILK);
        }
    }
    duck(a);duck(b);ribbon(a,b);
    // Short-range ambient occlusion where the scarf, beak and wings
    // meet the body, with a finite radius to avoid darkening the horizon.
    int r=max(1,int(zoom*scalePx*6));
    for(int y=2*r;y<H-2*r;y++)for(int x=2*r;x<W-2*r;x++){
        int i=y*W+x;
        float z=depth[i];
        if(z<0)continue;
        float occ=0;
        for(int k:{r,-r,W*r,-W*r,2*r+W*r,-2*r-W*r,r-2*r*W,-r+2*r*W}){
            float dz=depth[i+k]-z;
            occ+=sat((dz-8)*.046f)*sat(1-dz*.006f);
        }
        if(occ>0)over(i,0x4a1821,min(.38f,occ*.093f));
    }
    for(int j=0;j<5;j++){
        float u=sat((t-68.25-j*.61)/3.6);
        heart(960+92*sin(2*j+u*3),359-218*u,351,(28+8*(j%2))*sin(pi*u),red);
    }
}
void dim(float strength){
    if(strength<=0)return;
    for(int i=0;i<W*H;i++)over(i,0x270e23,strength);
}
void rect(float x,float y,float w,float h,Col c,float opacity){
    for(int j=max(0,int(y*scalePx));j<min(H,int((y+h)*scalePx));j++)
    for(int k=max(0,int(x*scalePx));k<min(W,int((x+w)*scalePx));k++)over(j*W+k,c,opacity);
}
// Printed photographs contain the actual exposure, before viewfinder graphics.
void printPhoto(int n,float x,float y,float w,float angle,bool caption){
    float ca=cos(angle),sa=sin(angle),dw=w*scalePx;
    float cxp=x*scalePx,cyp=y*scalePx;
    float half=caption?.36:.327;
    int top=max(0,int(cyp-.52*dw)),bottom=min(H,int(cyp+.52*dw));
    for(int j=top;j<bottom;j++)for(int k=max(0,int(cxp-.58*dw));k<min(W,int(cxp+.58*dw));k++){
        float dx=(k-cxp)/dw,dy=(j-cyp)/dw;
        float u=ca*dx+sa*dy,v=ca*dy-sa*dx;
        if(abs(u)>.5||abs(v)>half){
            if(abs(u-.005)<.503&&abs(v-.018)<half+.003)over(j*W+k,0x271126,.33);
            continue;
        }
        int a=int((u/.944+.5)*W),b=int(((v+half-.028)/.531)*H);
        buf[j*W+k]=(a>=0&&b>=0&&a<W&&b<H)?photos[n][b*W+a]:RGB{255,249,230};
    }
    if(caption)label(5+n,x,y+w*.277,1,w/1240,0x73203e,false);
}
void frame(){
    float actual=t;
    cx=960;cy=540;zoom=1;
    bool album=t>=81;
    if(album){
        fill(depth.begin(),depth.end(),-1000);background();dim(.54);
        for(int i=0;i<4;i++){
            float u=smooth((t-81-i*.62)/.81);
            if(u>0)printPhoto(i,304+i*438,lerp1(1343,417+52*(i%2),u),509,(i%2?.095:-.091)+.47*(1-u),false);
        }
        label(9,960,765,p(83.7,89,.6));
        label(10,960,856,p(84.8,89,.57));
        label(11,960,815,p(89,91.98,.44));
        heart(960,929,555,36*p(89.4,91.98,.42),red);
    }else{
        float closeA=p(20.95,23.85,.78)+p(56.99,59.99,.7);
        float closeB=p(33.9,36.8,.77);
        zoom=1.13+.68*(closeA+closeB)+.21*p(63,69.5,1.9)+.19*e(78,81);
        cx+=214*(closeB-closeA);
        cy-=24*(closeA+closeB);
        float track=p(42.1,50.3,2.34);
        cx-=373*track;
        zoom+=.16*track;
        cy+=57*p(41.95,45.3,.65)-35*swing(45.12,46.31);
        for(float f:shutters)if(t>=f&&t<f+.18)t=f;
        scene();
        t=actual;
        dim(.54*e(80.48,81));
        label(0,960,414,p(.23,4.68,.66),1,0x792141,false);
        label(1,960,548,p(1.15,4.6,.68),1,0x64213a,false);
        label(12,1180,136,p(22.3,24.9,.49),1,0x6d1837,false);
        label(13,735,142,p(34.65,36.87,.43),1,0x6d1837,false);
        label(14,960,191,p(37,39.52,.43),1,0x6d1837,false);
        for(int i=0;i<4;i++){
            float f=shutters[i],dt=t-f;
            if(dt>=-3&&dt<0){
                int count=int(dt+3);
                for(int x:{90,1830})for(int y:{85,995}){
                    rect(x==90?x:x-85,y,85,5,0xfffaf1,.9);
                    rect(x,y==85?y:y-85,5,90,0xfffaf1,.9);
                }
                rect(140,110,196,73,0x2c1227,.75);
                label(19,208,141,1);label(15+i,296,141,1,1,0xffbc9c);
                label(2+count,1720,160,1,1+.27*(1-smooth((dt+3-count)*3)),0x85193c,false);
            }
            if(dt>=0&&dt<.33)rect(0,0,1920,1080,0xfffbed,1-smooth(dt/.32));
            if(dt>.33&&dt<4.69){
                float on=e(f+.34,f+1.1),off=e(f+4.05,f+4.68);
                dim(.58*(on-off));
                printPhoto(i,960+off*360,540+1150*(1-on)-1150*off,1264+38*bounce(f+1.08,11,4),(i%2?.016:-.016)+.32*(1-on)+.18*off,true);
            }
        }
    }
    dim(1-e(0,.62)+e(91.48,92));
}
int main(int argc,char**argv){
    string dir=argv[1];
    ifstream(dir+"/lagoon",ios::binary).read((char*)bg,sizeof(bg));
    ifstream(dir+"/wood",ios::binary).read((char*)tabletop,sizeof(tabletop));
    ifstream file(dir+"/titles",ios::binary);
    for(auto &l:labels){
        file.read((char*)&l.w,4);file.read((char*)&l.h,4);
        l.map.resize(l.w*l.h);file.read((char*)l.map.data(),l.map.size());
    }
    if(!file)return 2;
    W=atoi(argv[2]);H=W*9/16;scalePx=W/1920.f;
    buf.resize(W*H);depth.resize(W*H);
    cx=960;cy=540;zoom=1.13;
    for(int n=0;n<4;n++){t=shutters[n];scene();photos[n]=buf;}
    for(int f=atoi(argv[3]);f<atoi(argv[4]);f+=argc>5?atoi(argv[5]):1){
        t=f/24.f;frame();fwrite(buf.data(),3,buf.size(),stdout);
    }
    return 0;
}
