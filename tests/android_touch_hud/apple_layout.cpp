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
    {   // ReDemake (style 4): native GameCube dress, ReDemake functions by key.
        Layout rd;for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(4,i);
        rd.build(4,844,390,{0,0,0,0},1,0,false,true,p,b);
        auto a=rd.find("a"),x=rd.find("b"),y=rd.find("cd"),bb=rd.find("l");
        assert(a&&x&&y&&bb);
        // ABXY labels on the style-4 binding keys: A Action, X Attack, Y Jump, B Put Away.
        assert(a->label=="A"&&x->label=="X"&&y->label=="Y"&&bb->label=="B");
        assert(a->mask==0x8000&&x->mask==0x4000&&y->mask==0x01000000&&bb->mask==0x20);
        assert(rd.find("z")->label=="L"&&rd.find("cl")->label=="LB");
        assert(rd.find("fairy")->label=="R"&&rd.find("r")->label=="Z");
        assert(rd.find("r")->color==0x7b5ea7&&y->color==0x7b5ea7); // purple Z pill and Y
        assert(a->bounds.w>x->bounds.w&&a->bounds.w>bb->bounds.w); // big green A
        assert(x->bounds.w==x->bounds.h&&y->bounds.w==y->bounds.h); // round X chip / Y, no beans
        assert(bb->bounds.cx()<a->bounds.cx()&&bb->bounds.cy()>a->bounds.cy()); // B left-below A
        assert(x->bounds.cx()>a->bounds.cx()&&x->bounds.cy()<a->bounds.cy()); // X chip upper-right
        assert(y->bounds.cx()<a->bounds.cx()&&y->bounds.cy()<a->bounds.cy()); // Y upper-left
        auto overlap=[](Bounds u,Bounds v){return u.x<v.x+v.w&&v.x<u.x+u.w&&u.y<v.y+v.h&&v.y<u.y+u.h;};
        assert(!overlap(a->bounds,x->bounds)&&!overlap(a->bounds,y->bounds)&&!overlap(a->bounds,bb->bounds));
        assert(!overlap(x->bounds,y->bounds)&&!overlap(bb->bounds,y->bounds));
        // Pills on top, Z under R, round quick button under Z, all clear of the X chip.
        assert(rd.find("z")->bounds.y<rd.find("cl")->bounds.y);
        assert(rd.find("fairy")->bounds.y<rd.find("r")->bounds.y);
        assert(rd.find("r")->bounds.y+rd.find("r")->bounds.h<=rd.find("cr")->bounds.y);
        assert(!overlap(rd.find("cr")->bounds,x->bounds));
        // D-pad clears the LB pill; big stick clears D-pad and the bottom bar.
        assert(rd.find("cl")->bounds.y+rd.find("cl")->bounds.h<=rd.find("pad")->bounds.y);
        auto move=rd.find("move");assert(move&&move->bounds.w==140*rd.unit);
        assert(rd.find("pad")->bounds.y+rd.find("pad")->bounds.h<=move->bounds.y);
        // Bottom bar: Pause/Aim/Map/Journal/Navi/Settings in order, semantic masks.
        const char* bar[6]={"start","aim","openmap","journal","navi","settings"};
        for(int i=0;i<6;i++) {
            auto seg=rd.find(bar[i]);assert(seg);
            assert(seg->bounds.y>=move->bounds.y+move->bounds.h);
            if(i)assert(seg->bounds.x>=rd.find(bar[i-1])->bounds.x+rd.find(bar[i-1])->bounds.w-0.01f);
        }
        assert(rd.find("aim")->mask==TOUCH_MASK_FIRST_PERSON);
        assert(rd.find("openmap")->mask==TOUCH_MASK_OPEN_MAP);
        assert(rd.find("journal")->mask==TOUCH_MASK_OPEN_JOURNAL);
        assert(rd.find("navi")->mask==TOUCH_MASK_NAVI);
        assert(rd.find("start")->mask==0x1000); // Start binding unchanged
        assert(!rd.find("map")); // old minimap footer pill replaced by the bar
        auto look=rd.find("look");assert(look);
        assert(!overlap(look->bounds,a->bounds)&&!overlap(look->bounds,bb->bounds));
        assert(!overlap(look->bounds,rd.find("settings")->bounds));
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
