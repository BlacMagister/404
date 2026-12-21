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
        int sy=clamp(int(1250+(h-472)*1.36),0,2079);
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
        glow(x,y,4+noise(i)*15,2+noise(i)*6,0xfff8cf,.67,1);
    }
    for(int i=0;i<25;i++){
        float x=-204+99*i,y=19+107*sin(.0025*x+.32);
        float a=.92+.08*sin(3*t+6*i);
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
            float tex=finish==FELT?(noise(unsigned((u+900)*1.9)*731+unsigned((v+800)*1.9)*9109)-.5f)*.098f:0;
            Col result=c*(light+tex)+Col(95,53,18)*rim+Col(16,9,10)*(1-key);
            if(finish==GLASS) result=c*(.69f+key*.25f)+Col(118,99,105)*(spec*spec*.8f+(.23f*(1-nz)));
            if(finish==SILK)result=result+Col(48,30,17)*spec;
            if(finish==PLAIN)result=c;
            buf[i]=result.px();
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
struct Duck {
    int d;
    float x,y,hx,hy,turn,lean,blink,happy,flap,step,walk,blush;
};
const int honey=0xffd042,cream=0xfff5e3,red=0xf22d56,orange=0xff812d,brown=0x361a22;
float sneeze(){return hump(37.88,38.55)+.6*hump(65.15,65.75);}
Duck actor(int d){
    bool boy=d==1;
    float entry=boy?e(5.7,13.2):e(13,18.8);
    float walk=sin(entry*pi)+.56*hump(52,57);
    float stride=entry*(boy?15:11)*pi+6*pi*e(52,57);
    float kiss=e(52,56.4)-e(59.7,61.8);
    float cuddle=e(55,58);
    float x=boy?lerp1(-448,588,entry):lerp1(2310,1332,entry);
    x+=d*(148*cuddle+39*kiss);
    float fall=boy?hump(38.04,39.15):0;
    x-=83*fall;
    float y=849-24*abs(sin(stride))-49*fall;
    float sniff=p(23,38.45,1.6);
    float ah=hump(26,28)+hump(29,32)+hump(35.8,38)+.75*hump(63,65.25);
    float laugh=p(46.1,51.8,.7);
    float sad=p(39.6,47.8,1.6);
    float lean=boy?.085*sin(stride)*walk+.19*sad-.29*fall+.115*p(48,52):.12*sin(stride)*walk-.26*ah+.42*sneeze()+.13*sniff+.13*laugh*sin(t*11);
    float hx=x+d*(17+18*kiss+32*lean)+(!boy?-86*sniff-74*sneeze():0);
    float hy=y-344+5*sin(3*t+(boy?1:0))+ (boy?33*sad-12*hump(49,50): -33*ah+59*sneeze()-22*abs(sin(10*t))*laugh+27*sniff);
    hy+=boy?9*kiss:-13*kiss;
    float blink=0;
    for(float b:{8.f,11.7f,15.1f,19.5f,22.4f,25.f,28.5f,32.4f,34.6f,36.7f,38.f,39.f,42.f,43.8f,49.3f,52.1f,61.8f,66.f,73.f,79.f})
        blink=max(blink,hump(b+(boy?0:.21),b+(boy?.21:.43)));
    float happy=boy?p(10,13)+p(32.7,35.1)+p(56,61)+p(69,78):laugh+p(55.8,60.3)+p(68,78);
    blink=max(blink,boy?fall:max(sneeze(),ah*.86f));
    float turn=boy?.62-.57*p(40,51,1.5):.69-.54*p(46,50,1);
    turn+=(boy?.28:.43)*kiss;
    turn-=.49*e(67,70);
    return {d,x,y,hx,hy,turn,lean,sat(blink),sat(happy),walk*.5f+(!boy?laugh:.4f*hump(33,34)),stride,walk,boy?e(55,57):.44f};
}
void duck(Duck a){
    int d=a.d;
    bool boy=d==1;
    float x=a.x,y=a.y,hx=a.hx,hy=a.hy;
    Col main=boy?honey:cream,wing=boy?0xffb51b:0xffe5c9;
    glow(x,875,290,64,0x300f1d,.55,2);glow(x,874,171,28,0x260b13,.7,2);
    for(int k:{-1,1}){
        float lift=max(0.f,k*sin(a.step));
        ball(x+65*k+27*k*cos(a.step)*a.walk,857-48*lift+min(0.f,y-825),33,62,25,33,orange,k*.05,SILK);
    }
    ball(x,y-135,0,158,155,130,main);
    ball(x+d*25,y-118,51,122,122,92,boy?0xffe497:0xfffbeb);
    for(int k:{-1,1}){
        float flap=sin(a.step)*a.walk*.45+a.flap*sin(12*t);
        float reach=(boy&&k==1)?p(6,43,1):0;
        ball(x+k*(143+reach*30),y-142-50*reach+flap*20,85,49,99,63,wing,k*(.38+flap+.68*reach));
    }
    if(boy){
        ball(x,y-218,123,144,41,49,0xb61544,-.02);
        ball(x-86,y-161,155,30,88,26,red,.34);
        ball(x-106,y-103,176,29,9,8,0xffb79e,.34);
        ball(x,y-225,151,151,39,40,red);
    }
    float angle=d*a.lean;
    auto piece=[&](float u,float v,float z,float w,float h,float r,Col c,float roll=0,Finish mat=FELT){
        ball(hx+u*cos(angle)-v*sin(angle),hy+v*cos(angle)+u*sin(angle),z,w,h,r,c,roll+angle,mat);
    };
    glow(hx,hy+153,151,67,0x582035,.32,2);
    piece(0,0,66,192,174,155,main);
    piece(-d*21,-164,70,21,46,24,main,-d*.74);
    piece(d*6,-163,67,16,35,22,main,d*.39);
    if(!boy){
        for(int k:{-1,1}){
            piece(102+36*k,-145,178,47,36,24,red,k*.36,SILK);
            piece(102+43*k,-144,200,23,9,8,0xcb1345,k*.2);
        }
        piece(102,-141,202,23,27,26,0xff6282,0,SILK);
    }
    float look=d*a.turn*116;
    for(int k:{-1,1}){
        float xx=look+k*(80-34*a.turn),yy=-4;
        float cheek=clamp(xx+k*21,-147.f,147.f);
        piece(cheek,39,219,29-8*a.turn,15+5*a.blush,7,a.blush>.7?0xff5d67:0xff9081,.13*k);
        if(a.happy>.48){
            for(int j=-7;j<=7;j++)piece(xx+2.5*j,yy+.22*j*j,237,4.6,4.6,3,brown);
        }else{
            float h=max(2.f,27*(1-a.blink));
            piece(xx,yy,235,20,h,13,brown,0,GLASS);
            if(h>12){
                piece(xx-6,yy-h*.38,250,6,6,3,0xfff9dd,0,PLAIN);
                piece(xx+6,yy+h*.33,250,2.7,2.7,2,0xffdab7,0,PLAIN);
            }
        }
        if(boy&&t>38&&t<54)piece(xx,yy-45,230,18,4,5,0xb86532,k*.29);
    }
    float gape=(!boy?max(sneeze(),p(46,51)*abs(sin(t*11))):.68*p(38,40.6));
    piece(look,39,239,43,12+16*gape,26,0x942437,0,SILK);
    piece(look,47+15*gape,247,39,13,27,0xff7627,0,SILK);
    piece(look,29-7*gape,248,49,18,39,0xff9825,0,SILK);
    piece(look-12,23-7*gape,286,9,3,3,0xffd875,0,SILK);
}
void flower(Duck a){
    float offer=e(19,23),drop=e(39,43),blow=e(38,38.84);
    float x=a.x+242+100*offer,y=a.y-365+28*offer+54*drop;
    float endx=a.x+172,endy=a.y-192;
    float ang=atan2(x-endx,endy-y);
    {
        float dx=lerp1((x+endx)/2,943,drop),dy=lerp1((y+endy)/2,895,drop);
        float len=lerp1(hypot(x-endx,y-endy)/2+12,114,drop);
        ang=lerp1(ang,1.64,drop);
        float tipx=dx+sin(ang)*(len-9),tipy=dy-cos(ang)*(len-9);
        glow(973,918,201,28,0x32112a,.56*drop,2);
        ball(dx,dy,124+200*drop,10,len,9,0x469555,ang);
        ball(dx+33,dy-13,134+200*drop,48,18,14,0x70b652,-.44);
        ball(tipx,tipy,165+200*drop,46,46-drop*18,34,0xff982c,0,SILK);
    }
    for(int i=0;i<12;i++){
        float theta=i*pi/6;
        float u=e(38+i*.019,39.75+.068*i);
        float rad=theta+.13*sin(t*2);
        float startx=x+75*sin(rad),starty=y-75*cos(rad);
        float target=theta+a.lean;
        float px=lerp1(startx,a.hx+195*sin(target),u)+sin(u*pi)*cos(i*2.3)*164;
        float py=lerp1(starty,a.hy-178*cos(target),u)-sin(u*pi)*(155+12*i);
        float transfer=e(65.32+.055*i,66.5+.09*i);
        float back=transfer*pi;
        if(i>=6){
            Duck b=actor(-1);
            float dest=pi*(i-8.5f)/5;
            px=lerp1(px,b.hx+192*sin(dest),transfer);
            py=lerp1(py,b.hy-178*cos(dest),transfer)-140*sin(back);
            rad=lerp1(rad,dest,transfer)+2*back;
        }else{
            float dest=pi*(i-2.5f)/5;
            px=lerp1(px,a.hx+192*sin(dest),transfer);
            py=lerp1(py,a.hy-178*cos(dest),transfer);
            rad=lerp1(rad,dest,transfer);
        }
        float size=1+.35*u;
        ball(px,py,117-119*u,26*size,62*size,25,i%2?0xfff5de:0xffcccb,rad+pi*2*u);
    }
    if(!blow)for(int i=0;i<17;i++){
        float angle=i*2.4f,r=8*sqrt(i);
        ball(x+cos(angle)*r,y+sin(angle)*r,200,5,5,5,0xffcf36);
    }
}
void frame(){
    fill(depth.begin(),depth.end(),-1000);
    Duck a=actor(1),b=actor(-1);
    cx=960;cy=540;zoom=1;
    if(t<6){zoom=1.13-.13*e(0,6);}
    else if(t>=10&&t<14){cx=a.hx+95;cy=532;zoom=1.58+.19*e(10,14);}
    else if(t>=17&&t<19.4){cx=b.hx-32;cy=501;zoom=1.91;}
    else if(t>=20&&t<26){zoom=1+.3*e(20,26);}
    else if(t>=26&&t<32.6){zoom=1.9+.28*e(26,32.6);cx=1114;cy=510;}
    else if(t>=32.6&&t<35.35){zoom=1.85;cx=736;cy=497;}
    else if(t>=35.35&&t<38){zoom=1.67+.55*e(35.35,38);cx=1131;cy=496;}
    else if(t>=38&&t<42){zoom=1+.06*hump(38,38.8);cx+=13*sin(t*57)*hump(38,38.8);}
    else if(t>=42&&t<46){zoom=1.47+.18*e(42,46);cx=607;cy=511;}
    else if(t>=46&&t<49){zoom=1.81;cx=b.hx;cy=513;}
    else if(t>=49&&t<63){zoom=1.12+.32*e(51,58);cy=522;}
    else if(t>=63&&t<69){zoom=1.47;cy=540;}
    else if(t>=69){zoom=1.19-.19*e(69,82);cy=498;}
    background();
    flower(a);
    duck(a);duck(b);
    float love=e(55.86,56.7);
    for(int i=0;i<9;i++){
        float u=fmod(max(0.f,t-55.85f)+i*.43f,3.87f)/3.87;
        if(t<55.85+i*.43)continue;
        if(t>69&&u>.41)continue;
        heart(964+sin(i*14.3f)*u*553,401-u*386,337,(26+17*noise(i))*sin(pi*u)*love*(1-e(68.6,69.4)*smooth((u-.28)/.13)),red);
    }
    if(t>=57&&t<61)for(int i=0;i<3;i++)heart(1034+42*i,312-50*sin(i*1.7)-35*e(57,61),326,22*p(57,61),red);
    for(int y=H*.773;y<H;y++){
        float dim=.54f*smooth((float(y)/H-.773f)/.24f);
        for(int x=0;x<W;x++)over(y*W+x,0x331128,dim);
    }
    label(0,960,442,p(.25,5.7,.75),1,0x83253c,false);
    label(1,960,566,p(.9,5.5,.6));
    auto sub=[](int id,float a,float b){label(id,960,977,p(a,b,.37),1.15);};
    sub(2,6.2,9.87);sub(3,10.24,13.7);sub(4,19.8,24.4);
    sub(5,26,28);sub(6,29.2,32);sub(7,33,35.3);sub(6,36,37.98);
    label(8,960,175,p(38,39.52,.18),.92+.28*hump(38,38.5),0xfff3c3);
    sub(9,41.6,45);sub(10,49.3,51.1);sub(11,51.5,53.3);sub(12,53.5,56.7);
    sub(17,63,65.1);sub(18,65.25,66.94);sub(19,67,70.4);
    for(int j=0;j<2;j++){
        float start=70.5+j*5.6;
        float alpha=p(start,start+5.45,.73);
        label(13+2*j,960,176,alpha,1,0x772031,false);
        label(14+2*j,960,977,alpha);
    }
    float f=sat(1-e(0,.7)+e(81.46,82));
    if(f>0)for(int i=0;i<W*H;i++)over(i,0x280d23,f);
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
    for(int f=atoi(argv[3]);f<atoi(argv[4]);f+=argc>5?atoi(argv[5]):1){
        t=f/24.f;frame();fwrite(buf.data(),3,buf.size(),stdout);
    }
}
