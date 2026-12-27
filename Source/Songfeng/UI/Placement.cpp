#include "UI/Symbols.h"

namespace Pine
{
    void Pass::Picker(Pen& D)const
    {
        using namespace UI;
        if(!Sites.IsValidIndex(SiteMenu)||Casting||Selected>=0)return;
        const P Anchor=D.Project(At(Sites[SiteMenu],27));
        const double R=(D.Project(At(Sites[SiteMenu]+P(99,0),27))-Anchor).Size();
        constexpr double Width=510,Height=228;
        const double Gap=FMath::Clamp(R+24.,68.,151.);
        const bool Right=Anchor.X<D.CX;
        double Left=FMath::Clamp(Anchor.X+(Right?Gap:-Width-Gap),20.,D.W-Width-20.);
        double Top=FMath::Clamp(Anchor.Y-Height*.5,162.,D.H-Height-182.);
        double Yi=FMath::Clamp(Anchor.Y,Top+23.,Top+Height-23.);
        const double Side=Right?Left:Left+Width;
        if(Anchor.X>0&&Anchor.X<D.W&&Anchor.Y>96.&&Anchor.Y<D.H-115){
            P Q(Side,Yi);
            P Pin=Anchor+(Q-Anchor).GetSafeNormal()*(R+4.);
            D.Stroke(Pin,Q,4,Dark);D.Stroke(Pin,Q,2,Gold);
            D.Dot(Pin,5.5,Gold,4);
        }
        Card(D,{Left,Top,Width,Height});
        Heading(D,Left+19,Top+28,TEXT("选择塔楼"));
        D.Left(TEXT("塔位 ")+N(SiteMenu+1),Left+163,Top+29,17,Sub,false);
        D.Left(TEXT("移入预览射程"),Left+306,Top+29,16,Dim,false);
        double Drop=D.Control({Left+459,Top+9,39,38},32);
        Icon(D,Glyph::Close,{Left+478,Top+28+Drop},12,Gold);

        for(int I=0;I<3;I++){
            const auto& W=Types[I];
            const Col Dye=C(Hues[I]);
            const bool Enough=W.Cost<=Coins;
            int Id=Action::Purchase+I;
            Box2 A{Left+12.+I*165.,Top+55,156,160};
            bool Show=VisibleKind()==I;
            double Y=A.Y+D.Control(A,Id,false,true,Enough?Dye:Coral,Show);
            double X=A.Center().X;
            Portrait(D,{X,Y+35-D.HoverFade(Id)*2},I,29.);
            Key(D,{A.X+20,Y+21},N(I+1),22,Dye);
            D.Text(W.Name,X,Y+80,21,Dye);
            const double Length=LengthInRange(Sites[SiteMenu],W.Radius);
            D.Text(FString::Printf(TEXT("覆盖 %.1f 米"),Length),X,Y+107,17,Sub,false);
            if(Enough){
                Coin(D,{X-24,Y+136},10);
                D.Text(N(W.Cost),X+11,Y+136,20,Gold);
            }else{
                D.Text(N(W.Cost)+TEXT(" 金 · 差 ")+N(W.Cost-Coins),X,Y+136,17,Coral);
            }
        }
    }
    void Pass::Tooltip(Pen& D)const
    {
        using namespace UI;
        if(D.HotAge<.18||Casting||T<TipEnd)return;
        const int Id=D.HotId;
        FString Title,Note;
        Col Dye=Gold;
        if(Id>=20&&Id<=22){
            const int I=Id-20;
            const auto& W=Types[I];Dye=C(Hues[I]);
            Title=W.Name+FString::Printf(TEXT("   %.0f 伤害   /   %.2f 秒   ·   射程 %.2f 米"),W.Damage,W.Cycle,W.Radius/100.);
            if(Coins<W.Cost){Note=TEXT("还差 ")+N(W.Cost-Coins)+TEXT(" 金币");Dye=Coral;}
            else if(SiteMenu>=0)Note=TEXT("在塔位 ")+N(SiteMenu+1)+TEXT(" 建造    ·    余 ")+N(Coins-W.Cost)+TEXT(" 金");
            else Note=Armed&&Shop==I?TEXT("再次点击可收起    ·    右键取消"):TEXT("点选后可连续建造    ·    右键取消");
        }else if(Id==27){
            Title=TEXT("切换 1 倍和 2 倍速");Note=TEXT("按住 Shift 临时加速至 4 倍");Dye=Mint;
        }else if(Id==26){
            Title=FString::Printf(TEXT("陨火   ·   %.0f 范围伤害   ·   冷却 %.0f 秒"),SkillDamage,SkillDelay);
            Note=TEXT("击中减速敌人会碎冰。右键取消瞄准。");Dye=C(0xFFAF7E);
        }else return;
        double X=FMath::Clamp(D.Mouse.X,265.,D.W-265.);
        if(!Fighting)X=FMath::Max(X,D.CX-260.);
        double Y=D.H-173.;
        D.Cut({X-254,Y-41,508,82},9,Alpha(Dark,.99f),C(0x0C2428));
        D.Box(X-244,Y-40,488,2,Dye);
        D.Text(Title,X,Y-15,19,Dye);
        D.Text(Note,X,Y+15,17,Ivory,false);
    }
}
