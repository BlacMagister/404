#define main film_main
#include "film.cpp"
#undef main

int main(){
    for(int d:{-1,1})for(int f=1;f<2208;f++){
        t=(f-1)/24.f;
        auto a=actor(d);
        t=f/24.f;
        auto b=actor(d);
        for(int k=0;k<2;k++){
            assert(b.height[k]>=0);
            if(a.height[k]<.00001&&b.height[k]<.00001)
                assert(abs(a.foot[k]-b.foot[k])<.002);
        }
        bool airborne=(d==1&&t>44.9f&&t<45.62f);
        assert((min(b.height[0],b.height[1])>.001)==airborne);
        assert(abs(a.x-b.x)<19);
    }
    for(int i=0;i<4;i++){
        t=shutters[i];
        auto a=actor(1),b=actor(-1);
        assert((max(a.blink,a.happy)>.95)==(i==0||i==3));
        assert((max(b.blink,b.happy)>.95)==(i==1||i==3));
    }
    cout<<"Foot contacts, jump and shutter poses passed"<<endl;
}
