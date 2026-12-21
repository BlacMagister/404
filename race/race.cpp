#include <bits/stdc++.h>
using namespace std;
// Minimal Cairo ABI for typography on top of our depth-buffered scene.
extern "C" {
void *cairo_image_surface_create_for_data(unsigned char*,int,int,int,int);
void *cairo_create(void*);
void cairo_surface_mark_dirty(void*);
void cairo_surface_flush(void*);
void cairo_set_source_rgba(void*,double,double,double,double);
void cairo_rectangle(void*,double,double,double,double);
void cairo_fill(void*);
void cairo_move_to(void*,double,double);
void cairo_line_to(void*,double,double);
void cairo_show_text(void*,const char*);
void cairo_text_extents(void*,const char*,double*);
void cairo_select_font_face(void*,const char*,int,int);
void cairo_set_font_size(void*,double);
}
using C=unsigned;
const int W=1280,H=720,FPS=24;
C pixels[H][W];
float depth[H][W];
void *surface,*ctx;
double t;
double sat(double x){return clamp(x,0.,1.);}
double ease(double x){x=sat(x);return x*x*(3-2*x);}
double e(double a,double b){return ease((t-a)/(b-a));}
double pulse(double a,double b,double r=.4){return e(a,a+r)-e(b-r,b);}
C mixc(C a,C b,double f){
    double g=1-f;
    return (int((a>>16)*g+(b>>16)*f)<<16)|(int((a>>8&255)*g+(b>>8&255)*f)<<8)|int((a&255)*g+(b&255)*f);
}
C shade(C a,double f){return mixc(0,a,sat(f));}
struct V {
    double x,y,z;
    V operator+(V q)const{return {x+q.x,y+q.y,z+q.z};}
    V operator-(V q)const{return {x-q.x,y-q.y,z-q.z};}
    V operator*(double s)const{return {x*s,y*s,z*s};}
    double dot(V q)const{return x*q.x+y*q.y+z*q.z;}
    V cross(V q)const{return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
    V unit()const{return *this*(1/sqrt(dot(*this)));}
};
const V up{0,1,0};
V eye,lookDir,rightV,vertical;
double focal;
C fog;
void camera(V pos,V target,double f=810,double roll=0){
    eye=pos;lookDir=(target-eye).unit();
    V r=up.cross(lookDir).unit();
    rightV=r*cos(roll)+lookDir.cross(r)*sin(roll);
    vertical=lookDir.cross(rightV);focal=f;
}
V view(V a){a=a-eye;return {a.dot(rightV),a.dot(vertical),a.dot(lookDir)};}
V project(V p){double k=1/p.z;return {640+p.x*focal*k,360-p.y*focal*k,k};}
void tri(V a,V b,V c,C col){
    if(a.y>b.y)swap(a,b);
    if(b.y>c.y)swap(b,c);
    if(a.y>b.y)swap(a,b);
    int lo=max(0,int(ceil(a.y))),hi=min(H,int(ceil(c.y)));
    if(lo>=hi)return;
    V ac=(c-a)*(1/(c.y-a.y));
    for(int y=lo;y<hi;y++){
        V l=a+ac*(y-a.y);
        V r=y<b.y?a+(b-a)*((y-a.y)/(b.y-a.y)):b+(c-b)*((y-b.y)/(c.y-b.y));
        if(l.x>r.x)swap(l,r);
        int start=max(0,int(ceil(l.x))),end=min(W,int(ceil(r.x)));
        if(start>=end)continue;
        float dz=(r.z-l.z)/(r.x-l.x),z=l.z+dz*(start-l.x);
        for(int x=start;x<end;x++,z+=dz)
            if(z>depth[y][x]){depth[y][x]=z; pixels[y][x]=col;}
    }
}
void quad(V a,V b,V c,V d,C color,bool glow=false){
    V q[]={view(a),view(b),view(c),view(d)},out[8];
    int n=0;
    double z=0;
    for(int i=0;i<4;i++){
        V p=q[i],r=q[(i+1)%4];z+=p.z;
        if(p.z>.18)out[n++]=project(p);
        if((p.z>.18)!=(r.z>.18))out[n++]=project(p+(r-p)*((.18-p.z)/(r.z-p.z)));
    }
    if(n<3)return;
    C col=mixc(color,fog,sat((z*.25-14)/145)*(glow?.58:.94));
    for(int i=2;i<n;i++)tri(out[0],out[i-1],out[i],col);
}
void cube(V p,V size,C col,double yaw=0,double pitch=0,bool lit=true){
    V v=view(p);
    double radius=(size.x+size.y+size.z)*.54;
    if(v.z+radius<.18||abs(v.x)*focal>640*v.z+radius*(focal+640)||abs(v.y)*focal>360*v.z+radius*(focal+360))return;
    V x{cos(yaw),0,-sin(yaw)},z{sin(yaw),0,cos(yaw)};
    V ax[]={x*(size.x*.5),(up*cos(pitch)-z*sin(pitch))*(size.y*.5),(z*cos(pitch)+up*sin(pitch))*(size.z*.5)};
    for(int i=0;i<3;i++){
        V k=ax[i],u=ax[(i+1)%3],w=ax[(i+2)%3];
        if((eye-p).dot(k)<0)k=k*-1;
        V o=p+k;
        if((eye-o).dot(k)<=0)continue;
        double light=.74+.29*k.unit().dot({-.65,.94,-.21});
        quad(o-u-w,o+u-w,o+u+w,o-u+w,lit?shade(col,light):col,!lit);
    }
}
const C ink=0x11162b,white=0xfff7e7,aqua=0x21ffe5,gold=0xffcf34,rose=0xff3870;
C team[]={0x11e8d2,rose,0xffae16};
double keys(double u,initializer_list<pair<double,double>> list){
    auto it=list.begin();auto [a,v]=*it++;
    for(;it!=list.end();++it){auto [b,w]=*it;if(u<b)return v+(w-v)*ease((u-a)/(b-a));a=b;v=w;}
    return v;
}
double ramp(double u,double a,double b){
    double x=clamp(u-a,0.,b-a);return x*x/(2*(b-a))+max(0.,u-b);
}
double distanceAt(double u){
    return 21*(ramp(u,10,14)-ramp(u,138.5,144))
        +7*(ramp(u,34,35)-ramp(u,39,40))
        -10*(ramp(u,48,48.6)-ramp(u,51,53))
        +8*(ramp(u,85,87)-ramp(u,90,92))
        +10*(ramp(u,130,131)-ramp(u,138,139));
}
double gap(int i,double u){
    if(i==1)return keys(u,{{0,4},{10,4},{19,15},{33,29},{40,7},{48,9},{53,36},{68,26},{80,18},{90,6},{97,14},{108,5},{116,11},{125,35},{130,42},{138,-4},{144,-8}});
    if(i==2)return keys(u,{{0,2},{10,2},{17,7},{32,14},{39,-7},{47,-9},{53,17},{70,9},{76,-5},{84,-9},{94,-22},{120,-32},{138,-41},{144,-15}});
    return 0;
}
double lane(int i,double u){
    if(i)return i==1?-4.8:4.8;
    return keys(u,{{0,0},{15,0},{18,-1.9},{21,-1.9},{24,1.8},{26,1.8},{30,0},{42,0},{44,-1.7},{46,-1.7},{48,0},{52,0},{55,1.85},{58,1.85},{62,-1.8},{65,-1.8},{69,0},{79,0},{82,1.8},{86,1.8},{90,0},{101,0},{105,-1.9},{108,-1.9},{112,1.8},{114,1.8},{118.9,0}});
}
double center(double z){return 10*sin(z*.016)+16*sin(z*.007);}
double angle(double z){return atan(.16*cos(z*.016)+.112*cos(z*.007));}
V road(double x,double y,double z){return {center(z)+x,y,z};}
double D;
double takeoff=distanceAt(92),land=distanceAt(94);
double jump(double z){double u=sat((z-takeoff)/(land-takeoff));return 18*u*(1-u);}
V car(int i,double u){
    double z=distanceAt(u)+gap(i,u);
    return road(lane(i,u),jump(z),z);
}
const int drops[]={19,25,31,56,63,70,106,113,120};
const double finish=distanceAt(138);
double dusk,night;
C palette(C a,C b,C c){return mixc(mixc(a,b,dusk),c,night);}
void sky(){
    dusk=e(40,48);night=e(87,96);
    C top=palette(0x299afa,0xa14ade,0x100e38);
    fog=palette(0xffedcb,0xff9a66,0x9140ba);
    V sun=project(view(eye+V{.43,.21,1}*1000));
    for(int y=0;y<H;y++){
        double h=(360-y)/focal*vertical.y+lookDir.y;
        C c=mixc(fog,top,sat(h*1.85+.1));
        if(h<-.08)c=mixc(c,palette(0x169cdb,0xe04666,0x18103f),sat((-h-.08)*4));
        fill(pixels[y],pixels[y]+W,c);
        double dy=y-sun.y;
        if(sun.z>0&&abs(dy)<110)for(int x=max(0,int(sun.x)-110);x<min(W,int(sun.x)+111);x++){
            double r=hypot(x-sun.x,dy);
            if(r<65&&(night<.6||y%10<7))pixels[y][x]=palette(0xfffee1,0xffdd64,0xff639a);
            else if(r<110)pixels[y][x]=mixc(c,0xffcb84,.22*sat((110-r)/50));
        }
    }
}
void strip(double a,double b,double y,double z,double end,C c){
    quad(road(a,y,z),road(b,y,z),road(b,y,end),road(a,y,end),c);
}
void landscape(){
    int first=int(D/4);
    for(int j=first-35;j<=first+45;j++){
        double z=j*4;
        if(z>takeoff+1&&z<land-4)continue;
        C asphalt=palette(0x414760,0x453549,0x232249);
        strip(-7.8,7.8,0,z,z+4,j%2?asphalt:shade(asphalt,.97));
        for(int d:{-1,1}){
            strip(7*d,7.77*d,.015,z,z+4,j%2?white:palette(rose,gold,0xf832e3));
            strip(6.7*d,6.83*d,.023,z,z+4,white);
            strip(2.42*d,2.55*d,.022,z,z+2,0xaaaeca);
            cube(road(d*7.95,.29,z+2),{.34,.58,4.16},ink,angle(z+2));
            cube(road(d*7.95,.6,z+2),{.36,.09,4.16},palette(aqua,gold,0x6dffff),angle(z+2),0,false);
            if(j%2)continue;
            int k=abs(j*37+17*d+1053);
            double x=d*(11+k%7),h=4+k%9;
            if(z<distanceAt(44)){
                cube(road(x,-3.5,z),{6,6.5,7},0x49bd85);
                cube(road(x,2,z),{.75,5,.75},0x995558);
                for(int a=0;a<3;a++)cube(road(x+a*.55,3.6+1.35*a,z),{5.-a,2,4.-a*.55},a?0xff96bb:0xe75287,.22*a);
                cube(road(d*(30+k%12),h*.4,z),{9,h*1.6,9},0x81b1d6);
            }else if(z<takeoff){
                for(int a=0;a<4;a++)
                    cube(road(x+2*d,h*.24*a-2,z),{8.-a,h*.26,7.-a},a%2?0xea7a47:0xb84348,.13);
                cube(road(d*36,h*.42,z),{10,h*2,11},0x9d4468);
            }else{
                h*=1.8;
                cube(road(x,h*.5-4,z),{5,h+8,6},k%3?0x20194b:0x38317c);
                for(int a=0;a<h;a+=3)cube(road(x,a*1.,z),{5.08,.27,6.1},k%3?0x35d9ff:0xff419e,0,0,false);
                cube(road(2*x,h*.9,z),{8,h*3,8},0x231448);
            }
        }
    }
}
bool boost(){return (t>=34&&t<40)||(t>=85&&t<92)||(t>=130&&t<138);}
int xp(){return count_if(begin(drops),end(drops),[](int a){return t>=a;});}
void racer(int i){
    V pos=car(i,t),delta=car(i,t+.025)-car(i,t-.025);
    double yaw=angle(pos.z)+atan((lane(i,t+.05)-lane(i,t-.05))/max(.8,delta.z*2));
    double tilt=0;
    if(pos.z>takeoff&&pos.z<land)tilt=.27*sin(2*M_PI*(pos.z-takeoff)/(land-takeoff));
    V x{cos(yaw),0,-sin(yaw)},z{sin(yaw),0,cos(yaw)};
    auto at=[&](double a,double b,double c){return pos+x*a+up*(b*cos(tilt)+c*sin(tilt))+z*(c*cos(tilt)-b*sin(tilt));};
    auto part=[&](double a,double b,double c,double w,double h,double l,C col,bool lit=true){
        cube(at(a,b,c),{w,h,l},col,yaw,tilt,lit);
    };
    C paint=team[i],accent=i?white:gold;
    if(!i&&pulse(48,49.2)>.05&&int(t*12)%2)paint=white;
    if(pos.y<.01){
        V o=pos+up*.035;
        quad(o-x*1.25-z*1.95,o+x*1.25-z*1.95,o+x*1.25+z*1.95,o-x*1.25+z*1.95,0x17152e);
    }
    part(0,.47,0,1.91,.46,3.58,ink);
    part(0,.76,0,1.97,.44,3.35,paint);
    part(0,.95,1.13,1.72,.35,1.37,paint);
    part(0,1.14,1.22,.41,.05,1.2,accent);
    part(0,.51,1.86,2.28,.25,.27,ink);
    part(0,1.23,-1.46,2.55,.15,.49,paint);
    part(0,1.32,-1.46,.34,.06,.51,accent);
    part(0,.78,-1.72,1.66,.25,.17,ink);
    part(0,1.29,-.31,.94,.76,.76,ink);
    double bob=.032*sin(pos.z*1.8)+(!i?.22*pulse(48,48.8):0);
    part(0,1.86+bob,-.25,1.14,1.01,1.02,0xffbc74);
    part(0,2.3+bob,-.26,1.32,.46,1.19,paint);
    part(0,2.55+bob,-.26,.34,.06,1.2,accent);
    part(0,2.17+bob,.36,1.29,.15,.41,ink);
    part(0,1.94+bob,-.77,1.17,.52,.18,ink);
    part(0,1.53+bob,-.25,1.21,.21,1.08,accent);
    part(0,1.71+bob,.269,.23,.042,.052,ink);
    part(0,1.33,.54,.87,.12,.14,ink);
    double win=i==0?e(140,141):0;
    for(int d:{-1,1}){
        part(d*.24,1.93+bob,.276,.1,.19,.058,ink);
        part(d*.58,1.91+bob,-.24,.2,.54,.55,paint);
        part(d*.57,1.25+.32*win,.02-.21*win,.31,.36+.6*win,.72-.38*win,paint);
        part(d*.58,1.36+1.03*win,.42-.56*win,.33,.34,.34,0xffbe77);
        part(d*.68,.95,1.837,.39,.16,.05,0xfffabb,false);
        part(d*.54,.79,-1.813,.47,.122,.055,0xff1742,false);
        part(d*.63,1.06,-1.44,.12,.47,.18,ink);
        part(d*1.2,1.28,-1.46,.12,.37,.59,ink);
        part(d*.94,.72,0,.18,.21,1.52,accent);
        for(int q:{-1,1}){
            V hub=at(1.06*d,.45,1.14*q);
            for(int j=0;j<3;j++)
                cube(hub,{.52,.86,.49},0x16132a,yaw,j*M_PI/3+pos.z/.455);
            cube(hub+x*(.27*d),{.08,.52,.52},0x6e769a,yaw,pos.z/.455);
            cube(hub+x*(.32*d),{.08,.28,.28},accent,yaw,pos.z/.455);
        }
        part(d*.48,.44,-1.87,.35,.25,.25,0x8685a9);
        bool turbo=(!i&&boost())||(i==1&&t>120&&t<126);
        if(turbo){
            double l=1.7+.5*sin(54*t+i+d);
            part(d*.48,.44,-2-l/2,.22,.24,l,aqua,false);
            part(d*.48,.44,-2-l/3,.26,.13,l*.68,white,false);
        }
        if(!i&&xp()>=3)part(d*1.01,1,-.38,.18,.16,1.04,aqua,false);
        if(!i&&xp()==9)part(d*.89,1.4,-1.5,.41,.08,.59,gold,false);
    }
    if(i==0&&t>=70&&t<75.15){
        for(int j=0;j<16;j++){
            double u=j*M_PI/8+t*2;
            cube(at(1.66*cos(u),1.12+.32*sin(u*2+t*4),2.27*sin(u)),{.18,.23,.33},aqua,u,0,false);
        }
    }
}
void gates(){
    if(t>138){
        for(int k=0;k<175;k++){
            double y=8-fmod((t-138)*3.6+k*.273,9.);
            cube(road(6.9*sin(k*13.),y,D+4*cos(k*19.)),{.15,.2,.045},team[k%3],k+t*2,t*6+k,false);
        }
    }
    for(double s:{0.,distanceAt(44),distanceAt(90),finish}){
        if(abs(D-s)>150)continue;
        for(int d:{-1,1}){
            cube(road(d*7.25,3,s),{.75,6.3,.9},ink);
            cube(road(d*7.25,3,s),{.84,4.8,.94},s==finish?gold:aqua,0,0,false);
        }
        cube(road(0,6.12,s),{15.25,1.43,.92},ink);
        if(s==0)for(int j=-1;j<=1;j++)cube(road(j*1.35,6.1,s),{.92,.87,1.1},t>=10?aqua:t>=8+j?rose:0x492841,0,0,false);
        else for(int j=-12;j<=12;j++)for(int k=0;k<2;k++)if((j+k)%2)
            cube(road(j*.58,5.83+k*.58,s),{.58,.58,1.01},white);
        for(int j=-14;j<14;j++)for(int k=0;k<2;k++)if((j+k)%2)strip(j*.5,j*.5+.5,.042,s+k*.5,s+k*.5+.5,white);
    }
    for(int j:drops){
        double z=distanceAt(j),x=lane(0,j);
        if(t>=j&&t<j+.7){
            double u=(t-j)/.7;
            for(int k=0;k<22;k++){
                double a=k*2.4;
                cube(road(x+sin(a)*u*3,2.85+u*cos(a)*2.25,z+u*9),{.13,.23,.13},k%2?gold:white,a,t*8,false);
            }
        }
        if(t>=j||abs(z-D)>145)continue;
        for(int d:{-1,1})cube(road(x+d*.91,1.68,z),{.049,3.3,.049},gold,0,0,false);
        for(int k=0;k<3;k++){
            double a=t*3+k*M_PI/3;
            cube(road(x,2.88+.19*sin(5*t),z),{.79,1.27,.79},k==1?0xffe86b:0xffa722,a,.78,false);
        }
        strip(x-.61,x+.61,.038,z-.5,z+.5,gold);
    }
    for(int j:{44,48,75,82,103,115}){
        double z=distanceAt(j)+1.96;
        if(abs(z-D)>125)continue;
        bool hit=j==48||j==75;
        double x=hit?0:(j==44||j==103?1.65:-1.68);
        if(hit&&t>=j){
            double u=t-j;
            if(u>1.5)continue;
            for(int k=0;k<30;k++){
                double side=(k%2?1:-1)*(2+k%7);
                cube(road(u*side,.88+(k%8+2)*u-6*u*u,z+u*(9+k%8)),{.37,.37,.37},k%2?rose:gold,k+u*4,u*10);
            }
        }else{
            cube(road(x,.66,z),{2.78,1.32,.51},ink);
            for(int k=-2;k<=2;k++)cube(road(x+k*.53,.71,z),{.33,.86,.57},k%2?white:rose,0,0,false);
            cube(road(x,1.29,z),{2.8,.13,.57},rose,0,0,false);
        }
    }
    for(int a:{34,85,130}){
        double z=distanceAt(a);
        if(abs(D-z)>130)continue;
        for(int k=-2;k<3;k++)for(int j=-5;j<=5;j++)
            strip(lane(0,a)+j*.24-.12,lane(0,a)+j*.24+.12,.038,z+k*1.32-abs(j)*.16,z+k*1.32-abs(j)*.16+.58,aqua);
    }
}
void shot(){
    V p=car(0,t),r=car(1,t),b=car(2,t);
    double a=angle(D);
    V x{cos(a),0,-sin(a)},z{sin(a),0,cos(a)};
    auto follow=[&](double dx,double dy,double dz,double lead,double f=810){
        camera(p+x*dx+up*dy+z*dz,p+up*1.14+z*lead,f,.011*sin(t*3));
    };
    if(t<5)follow(5-6*e(0,5),2.9,6-1.5*e(0,5),0,780);
    else if(t<10)camera(p+V{0,5.7,-13},p+V{0,2.95,3});
    else if(t<14)follow(1,1.65,-8,3,690);
    else if(t<17)follow(5,2.2,6,0);
    else if(t>35&&t<39.7)camera((p+b)*.5+V{1,15,-13},(p+b)*.5,710);
    else if(t>41&&t<45)follow(0,11,-9,4,715);
    else if(t>48.1&&t<51.6)follow(3.7,2.2,6,0);
    else if(t>58&&t<61)follow(-4,2.3,-6,2,690);
    else if(t>71&&t<74)follow(0,7,-10,5,760);
    else if(t>75.2&&t<78.3)camera((p+b)*.5+V{0,9,12},(p+b)*.5,710);
    else if(t>87&&t<91)follow(2,2.55,-7,4,710);
    else if(t>=91&&t<95){
        
        follow(4.2,7.3,-13,3,660);
    }
    else if(t>98&&t<102)follow(-5,2,5.8,0);
    else if(t>107&&t<111)camera((p+r)*.5+V{0,9,-10},(p+r)*.5,735);
    else if(t>122&&t<126)camera(r+V{2,2.6,-7},r+V{0,1,4},695);
    else if(t>126&&t<129.5)follow(3,2,5,0,810);
    else if(t>134.7&&t<137.38)camera((p+r)*.5+V{0,19,-19},(p+r)*.5,715);
    else if(t>=137.38&&t<138.32)camera(road(7.35,4.45,finish+5),road(-1,1,finish),615);
    else if(t>=138.32)follow(-2+5*e(139,149),2.1,7.4,0,820);
    else follow(.55*sin(t),3.9+.85*sin(.7*t),-9,4,boost()?685:810);
}
void color(C c,double a){cairo_set_source_rgba(ctx,(c>>16)/255.,(c>>8&255)/255.,(c&255)/255.,a);}
void rect(double x,double y,double w,double h,C c,double a=1){
    color(c,a);cairo_rectangle(ctx,x,y,w,h);cairo_fill(ctx);
}
void text(string str,double x,double y,double size,C c=white,int align=0,double alpha=1){
    cairo_set_font_size(ctx,size);double ext[6];cairo_text_extents(ctx,str.c_str(),ext);
    color(c,alpha);cairo_move_to(ctx,x-align*ext[4]/2,y);cairo_show_text(ctx,str.c_str());
}
void hud(){
    cairo_surface_mark_dirty(surface);
    int pts=xp(),lv=1+pts/3,rank=1+(gap(1,t)>0)+(gap(2,t)>0);
    if(t<5){
        rect(0,486,1280,234,ink,.89);
        text("404   /   GRAND PRIX",63,535,24,aqua);
        text("NADI TURBO",57,634,98);
        text("KAI    #04",1216,592,36,gold,2);
        text("ROOKIE   /   LV. 1",1216,632,23,white,2);
        rect(0,713,1280*e(0,5),7,aqua);
    }else if(t<139){
        rect(38,30,234,86,ink,.91);rect(38,30,7,86,aqua);
        text("P"+to_string(rank),60,91,52);
        text("/ 3",144,90,22,0xb3c2dc);
        text("KAI",199,86,24,aqua);
        rect(939,30,303,86,ink,.91);
        text("LV. "+to_string(lv),955,72,29,gold);
        text(vector<string>{"ROOKIE","TURBO",t>=75?"TURBO":"PERISAI","OVERDRIVE"}[lv-1],1222,70,19,white,2);
        for(int j=0;j<3;j++)rect(957+90*j,87,84,10,pts==9||j<pts%3?gold:0x454c69);
        rect(361,58,558,8,ink,.75);
        for(int id:{2,1,0}){
            double x=361+558*sat((D+gap(id,t))/finish);
            rect(x-8,45+id*12,16,12,team[id]);
        }
        rect(38,624,280,63,ink,.9);
        text(D<distanceAt(44)?"01    TELUK SAKURA":D<takeoff?"02    NGARAI API":"03    KOTA NEON",54,664,21);
        int speed=round(3.6*(distanceAt(t+.01)-distanceAt(t-.01))/.02);
        rect(1028,611,214,76,ink,.91);
        text(to_string(speed),1152,668,48,boost()?aqua:white,2);
        text("KM/J",1223,666,21,white,2);
        if(t>=5&&t<7){
            for(int i=1;i<=2;i++){
                V q=project(view(car(i,t)+up*3.4));
                rect(q.x-59,q.y-27,118,38,ink,.9);
                text(i==1?"REX  01":"ZIO  02",q.x,q.y,21,team[i],1);
            }
        }
        if(t>=7&&t<11){
            rect(530,268,220,128,ink,.88);
            text(t<10?to_string(10-int(t)):"GO!",640,368,93,t<10?gold:aqua,1);
        }
        string msg;
        for(int j:drops)if(t>=j&&t<j+1.6){
            msg=pts%3?"KRISTAL   +1":"LEVEL UP   /   "+vector<string>{"","","TURBO","PERISAI","OVERDRIVE"}[lv];
            if(t<j+.23)rect(0,0,W,H,gold,.21*(1-e(j,j+.23)));
        }
        if(t>=11&&t<15)msg="3 KRISTAL   =   1 LEVEL";
        if(t>=53&&t<55.5)msg="KEJAR ZIO!";
        if(t>=79&&t<81)msg="TARGET   /   REX";
        if(boost())msg=t>129?"OVERDRIVE!":"TURBO!";
        if(t>=46&&t<48)msg="AWAS!";
        if(t>=48&&t<51){msg="BENTURAN   /   -36 KM/J";rect(0,0,W,H,rose,.32*(1-e(48,48.6)));}
        if(t>=72&&t<75)msg="PERISAI AKTIF";
        if(t>=75&&t<77.6)msg="PERISAI TERPAKAI";
        if(t>=92&&t<94.5)msg="LOMPATAN   /   42 M";
        if(t>=122&&t<126)msg="REX   /   TURBO";
        if(t>=126&&t<129.5)msg="OVERDRIVE SIAP";
        if(t>=95&&t<97.5)msg="SEKTOR TERAKHIR";
        if(t>=138)msg="FINIS!";
        if(!msg.empty()){
            rect(399,126,482,52,ink,.94);
            text(msg,640,162,26,(t>=46&&t<51)?rose:gold,1);
        }
        if(boost())for(int k=0;k<38;k++){
            double a=k*2.4,r=.7+.3*fmod(t*3+k*.17,1.);
            double x=cos(a)*730,y=sin(a)*418;
            color(white,.45);cairo_move_to(ctx,640+x*r,360+y*r);
            cairo_line_to(ctx,640+x*(r+.15),360+y*(r+.15));
            cairo_line_to(ctx,641+x*r,362+y*r);cairo_fill(ctx);
        }
    }else{
        rect(0,0,W,89,ink,.92);text("KAI    /    JUARA  01",640,62,44,gold,1);
        if(t>142){
            rect(48,212,312,271,ink,.93);
            text("HASIL AKHIR",72,260,28);
            for(int i=0;i<3;i++){
                double lo=136,hi=144;
                for(int j=0;j<28;j++){
                    double u=(lo+hi)/2;
                    if(distanceAt(u)+gap(i,u)<finish)lo=u;else hi=u;
                }
                char buf[40];snprintf(buf,sizeof(buf),"%02d:%05.2f",int((hi-10)/60),fmod(hi-10,60));
                text(vector<string>{"1   KAI","2   REX","3   ZIO"}[i],72,319+i*54,24,team[i]);
                text(buf,339,319+i*54,23,white,2);
            }
            rect(0,603,1280,117,ink,.94);
            text("LV. 4     /     9 KRISTAL     /     PIALA TELUK",640,675,31,aqua,1);
        }
    }
    rect(0,0,W,H,ink,1-e(0,.6)+e(148.7,150));
    cairo_surface_flush(surface);
}
int main(int argc,char**argv){
    surface=cairo_image_surface_create_for_data((unsigned char*)pixels,1,W,H,W*4);
    ctx=cairo_create(surface);cairo_select_font_face(ctx,"DejaVu Sans",1,1);
    for(int f=atoi(argv[1]);f<atoi(argv[2]);f+=argc>3?atoi(argv[3]):1){
        t=f/double(FPS);D=distanceAt(t);
        memset(depth,0,sizeof(depth));
        shot();sky();landscape();gates();
        for(int i=0;i<3;i++)racer(i);
        hud();fwrite(pixels,sizeof(pixels),1,stdout);
    }
}
