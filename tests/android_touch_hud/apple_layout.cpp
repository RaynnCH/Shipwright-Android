#define CVAR_PREFIX_SETTING "gSettings"
#include "../../soh/soh/Enhancements/controls/TouchHudLayout.h"
#include <cassert>
#include <limits>
int main() {
    using namespace TouchHud;
    assert(ActionMask(Navi)==0x20000 && ActionMask(Navi,true)==8);
    assert(ActionMask(Modifier1)==0x40 && ActionMask(Modifier2)==0x80);
    assert(ActionMask(ManualJump)==0x01000000 && ActionSlot(ManualJump)==-1);
    Placement p;Layout gc,modern,n64;std::array<int32_t,BindingCount> b;
    auto build=[&](Layout& l,int style,int state=0,bool edit=false) {
        for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(style,i);
        l.build(style,844,390,{47,0,47,21},1,state,edit,true,p,b);
    };
    build(gc,2);build(modern,3);build(n64,1);
    for(auto size:{std::array<float,2>{844,390},{956,440}}) {
        for(int style:{1,2}) {
            Layout l;for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(style,i);
            l.build(style,size[0],size[1],{62,0,62,21},1,0,false,true,p,b);
            auto diamond=[&](const char* up,const char* down,const char* left,const char* right) {
                auto u=l.find(up)->bounds,d=l.find(down)->bounds;
                auto a=l.find(left)->bounds,r=l.find(right)->bounds;
                assert(std::abs(u.cx()-d.cx())<.01f);
                assert(std::abs(a.cy()-r.cy())<.01f);
                assert(std::abs((r.cx()-a.cx())-(d.cy()-u.cy()))<.01f);
                assert(std::abs((a.cx()+r.cx())/2-u.cx())<.01f);
            };
            diamond("du","dd","dl","dr");
            if(style==1)diamond("cu","cd","cl","cr");
        }
    }
    for(auto key:{"settings","start","map"}) {
        assert(gc.find(key)&&modern.find(key));
        auto a=gc.find(key)->bounds,c=modern.find(key)->bounds;
        assert(a.x==c.x&&a.y==c.y&&a.w==c.w&&a.h==c.h);
    }
    {   // ReDemake (style 4): GameCube geometry, Xbox labels on the same keys/bindings.
        Layout rd;for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(4,i);
        rd.build(4,844,390,{0,0,0,0},1,0,false,true,p,b);
        auto a=rd.find("a"),x=rd.find("b"),y=rd.find("cd"),bb=rd.find("l");
        assert(a&&x&&y&&bb);
        assert(a->label=="A"&&x->label=="X"&&y->label=="Y"&&bb->label=="B");
        assert(rd.find("cl")->label=="LB"&&rd.find("z")->label=="LT");
        assert(rd.find("r")->label=="RB"&&rd.find("fairy")->label=="RT");
        assert(a->bounds.w>x->bounds.w&&a->bounds.w>bb->bounds.w); // big green A
        assert(x->bounds.w>x->bounds.h&&y->bounds.w>y->bounds.h); // X/Y beans
        assert(bb->bounds.cx()<a->bounds.cx()&&bb->bounds.cy()>a->bounds.cy()); // B left-below A
        assert(x->bounds.cx()>a->bounds.cx()); // X bean right of A
        assert(y->bounds.cy()<a->bounds.cy()); // Y bean above A
        auto overlap=[](Bounds u,Bounds v){return u.x<v.x+v.w&&v.x<u.x+u.w&&u.y<v.y+v.h&&v.y<u.y+u.h;};
        assert(!overlap(a->bounds,x->bounds)&&!overlap(a->bounds,y->bounds)&&!overlap(a->bounds,bb->bounds));
        auto look=rd.find("look");assert(look&&look->color==0xdfb52b); // yellow C-stick
        assert(look->bounds.cy()>a->bounds.cy()&&!overlap(look->bounds,a->bounds));
        assert(rd.find("z")->bounds.y+rd.find("z")->bounds.h<=rd.find("pad")->bounds.y); // LT pill clears D-pad
        assert(std::abs(rd.find("start")->bounds.cx()-422)<1); // Start centred
        assert(rd.find("settings")->bounds.x+rd.find("settings")->bounds.w<rd.find("start")->bounds.x);
    }
    assert(!n64.find("look")&&!n64.find("map"));
    build(n64,1,16|32);assert(n64.find("look")&&n64.find("map"));
    assert(gc.find("fairy")&&!gc.find("cu"));assert(modern.find("cu")&&!modern.find("fairy"));
    assert(std::abs(gc.find("cr")->bounds.cx()-gc.find("cl")->bounds.cx()-96)<.01f);
    p.show("pad",false);assert(!p.visible("pad"));p.show("du",true);assert(p.visible("pad"));
    p.show("settings",false);p.show("eye",false);assert(p.visible("settings")&&p.visible("eye"));
    p.set("a",.3,.4,1.2);auto saved=p;p.set("a",.8,.8,1);p=saved;
    assert(p.positions["a"][0]==.3f);p.set("a",std::numeric_limits<float>::quiet_NaN(),0,1);
    assert(p.positions["a"][0]==.3f);
    assert(ResizedScale(1,80,40,160,80)==2);assert(ResizedScale(1,80,40,10,5)==.5);
    for(int style=1;style<=3;style++)for(auto size:{std::array<float,2>{568,320},{844,390},{1024,768}}) {
        for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(style,i);
        b[13]=Disabled;Layout l;l.build(style,size[0],size[1],{20,0,20,20},1.5,16|32,false,true,p,b);
        for(auto& c:l.controls)assert(c.bounds.w>0&&c.bounds.h>0&&c.bounds.x>=0&&c.bounds.y>=0&&
            c.bounds.x+c.bounds.w<=size[0]+.01&&c.bounds.y+c.bounds.h<=size[1]+.01);
    }
}
