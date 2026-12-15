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
    {   // ReDemake (style 4) = GameCube (style 2) geometry/visual, ReDemake
        // functions by key, plus the centred bottom utility bar.
        Layout rd;for(int i=0;i<BindingCount;i++)b[i]=DefaultAction(4,i);
        rd.build(4,844,390,{47,0,47,21},1,0,false,true,p,b);
        // Every GameCube slot is reused at the exact same bounds; only the
        // key (hence binding/function) inside the slot changes. B/X are
        // swapped vs their GameCube slots (X Attack left of A, B Put Away
        // at the old X slot) and keep their own colours, so those two pairs
        // match on bounds only.
        const char* slotPairs[][2]={{"a","a"},{"b","b"},{"cd","cl"},{"l","cr"},
            {"fairy","cd"},{"z","z"},{"r","r"},
            {"du","du"},{"dd","dd"},{"dl","dl"},{"dr","dr"},
            {"move","move"},{"look","look"},{"eye","eye"}};
        for(auto& pair:slotPairs) {
            auto u=rd.find(pair[0]),v=gc.find(pair[1]);
            assert(u&&v);
            assert(u->bounds.x==v->bounds.x&&u->bounds.y==v->bounds.y&&
                   u->bounds.w==v->bounds.w&&u->bounds.h==v->bounds.h);
            if(std::string(pair[0])!="b"&&std::string(pair[0])!="l")
                assert(u->color==v->color);
        }
        assert(rd.find("b")->color==0x537397&&rd.find("l")->color==0xa13d42);
        // Sword sits left of A; Put Away is up where X used to be.
        assert(rd.find("b")->bounds.cx()<rd.find("a")->bounds.cx());
        assert(rd.find("l")->bounds.cy()<rd.find("a")->bounds.cy());
        // ABXY labels on the style-4 binding keys: A Action, X Attack,
        // Y Jump, B Put Away -- bindings unchanged by the B/X swap.
        auto a=rd.find("a"),x=rd.find("b"),y=rd.find("cd"),bb=rd.find("l");
        assert(a->label=="A"&&x->label=="X"&&y->label=="Y"&&bb->label=="B");
        assert(a->mask==0x8000&&x->mask==0x4000&&y->mask==0x01000000&&bb->mask==0x20);
        // Shoulder/extra slots keep every ReDemake function: L target,
        // Z use item (ItemDown, like GameCube's Z), R quick item,
        // LB quick-select on the Extra slot, next-quick on the C-up slot.
        assert(rd.find("z")->label=="L"&&rd.find("z")->mask==0x2000);
        assert(rd.find("fairy")->label=="Z"&&rd.find("fairy")->mask==4&&rd.find("fairy")->slot==2);
        assert(rd.find("r")->label=="R"&&rd.find("r")->mask==1&&rd.find("r")->slot==3);
        assert(rd.find("cl")->label=="LB"&&rd.find("cl")->mask==2&&rd.find("cl")->slot==1);
        // LB sits on GameCube's Extra slot (absent in gc defaults: that
        // binding is Disabled in style 2, so compare the slot formula).
        assert(std::abs(rd.find("cl")->bounds.cx()-.10f*844)<1.0f&&
               std::abs(rd.find("cl")->bounds.cy()-.25f*390)<.01f);
        assert(rd.find("cl")->bounds.w==52*rd.unit&&rd.find("cl")->bounds.h==27*rd.unit);
        auto next=rd.find("cr");assert(next&&next->mask==1);
        assert(std::abs(next->bounds.cx()-.69f*844)<.01f&&std::abs(next->bounds.cy()-.47f*390)<.01f);
        assert(next->bounds.w==28*rd.unit&&next->color==0xdfb52b);
        // Bottom bar: Pause/Aim/Map/Journal/Navi/Settings in order, centred,
        // semantic masks, clear of the move stick and B slot. (The fixed
        // look-stick home overlaps the bar's top edge as in GameCube's own
        // footer; bar segments win hit-testing, floating look draws no base.)
        const char* bar[6]={"start","aim","openmap","journal","navi","settings"};
        auto overlap=[](Bounds u,Bounds v){return u.x<v.x+v.w&&v.x<u.x+u.w&&u.y<v.y+v.h&&v.y<u.y+u.h;};
        for(int i=0;i<6;i++) {
            auto seg=rd.find(bar[i]);assert(seg);
            if(i)assert(seg->bounds.x>=rd.find(bar[i-1])->bounds.x+rd.find(bar[i-1])->bounds.w-0.01f);
            assert(!overlap(seg->bounds,rd.find("move")->bounds));
            assert(!overlap(seg->bounds,bb->bounds));
        }
        float barCentre=(rd.find("start")->bounds.x+rd.find("settings")->bounds.x+
                         rd.find("settings")->bounds.w)/2;
        assert(std::abs(barCentre-844/2)<.01f);
        assert(rd.find("aim")->mask==TOUCH_MASK_FIRST_PERSON);
        assert(rd.find("openmap")->mask==TOUCH_MASK_OPEN_MAP);
        assert(rd.find("journal")->mask==TOUCH_MASK_OPEN_JOURNAL);
        assert(rd.find("navi")->mask==TOUCH_MASK_NAVI);
        assert(rd.find("start")->mask==0x1000); // Start binding unchanged
        assert(!rd.find("map")); // minimap footer pill replaced by the bar
        assert(!rd.find("pad")); // GameCube D-pad faces, no Modern cross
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
