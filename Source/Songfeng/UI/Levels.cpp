#include "UI/WheelIcons.h"

namespace Pine
{
    namespace
    {
        using namespace UI;
        void WheelTip(Pen& D,const Pass& B,const WheelLayout& Wheel,const WheelSlot& Slot)
        {
            const int Id=Slot.Id,Site=B.Selected;
            const auto& A=B.Towers[Site];
            const bool Sell=Id==Action::Sell,Confirm=Sell&&B.ArmSell>B.T;
            const bool ShowKills=Id==Action::Target+A.Focus&&A.Dealt>0;
            const bool Assist=B.Fighting&&A.Kind==2;
            const bool Maxed=Id==Action::Mastery,Branch=Id==Action::SpecialA||Id==Action::SpecialB;
            const bool Second=Id==Action::SpecialB;
            const bool Upgrade=Branch||Id==Action::Raise;
            const UpgradeStep Step=Upgrade?B.Offer(Site,Second?2:1):UpgradeStep{};
            const bool Short=Step.Missing>0;
            const Col Tint=Sell||Short?Coral:Id==Action::Close?Ivory:
                Upgrade?(Second?Mint:Gold):Maxed?(A.Path==1?Gold:Mint):Mint;
            double W=Upgrade?238.:Maxed?242.:Sell?222.:Id==Action::Close?148.:206.;
            double H=Upgrade?130.+(Branch?26.:0.)+(Short?24.:0.):Maxed?128.:Sell?74.:Id==Action::Close?44.:ShowKills?102.:76.;
            if(Assist&&(Maxed||ShowKills))H+=24.;
            Box2 Rect=Wheel.ToolBox(Slot,W,H);
            const double X=Rect.X,Y=Rect.Y,M=Rect.Center().X;
            // A tooltip must never consume a click intended for another tower.
            Card(D,Rect,false);
            D.Box(X+20,Y+1.,W-40.,2.,Tint);
            if(Assist&&(Maxed||ShowKills))
                D.Text(TEXT("本波助碎冰 ")+N(A.Wave.Assists)+TEXT(" 次"),M,Y+H-19,16,Blue);
            if(Upgrade){
                Key(D,{X+27,Y+24},Second?TEXT("I"):TEXT("U"),24,Tint);
                FString Label=Branch?FString(Titles[A.Kind][Second?1:0])+TEXT(" · 3 级"):FString(TEXT("升至 2 级"));
                D.Left(Label,X+48,Y+24,19,Ivory);
                Coin(D,{X+164,Y+24},9.);
                D.Left(N(Step.Cost)+TEXT(" 金"),X+180,Y+24,17,Short?Coral:Gold);
                if(Branch)D.Text(Details[A.Kind][Second?1:0],M,Y+51,17,Second?Mint:Gold);
                const double Start=Y+(Branch?70.:44.);
                Rule(D,X+14,Start,W-28.);
                auto Stat=[&](int LineNo,const TCHAR* Name,const FString& From,const FString& To){
                    const double Row=Start+17.+LineNo*24.;
                    D.Left(Name,X+16,Row,16,Sub,false);
                    D.Text(From,X+82,Row,16,Ivory);
                    D.Text(TEXT("→"),X+136,Row,17,Dim);
                    D.Text(To,X+187,Row,17,Mint);
                };
                Stat(0,TEXT("伤害"),N(FMath::RoundToInt(B.Attack(Site))),N(FMath::RoundToInt(Step.Power)));
                Stat(1,TEXT("间隔"),FString::Printf(TEXT("%.2f 秒"),B.Cycle(Site)),FString::Printf(TEXT("%.2f 秒"),Step.Interval));
                Stat(2,TEXT("射程"),FString::Printf(TEXT("%.2f 米"),B.Reach(Site)/100.),FString::Printf(TEXT("%.2f 米"),Step.Range/100.));
                if(Short)D.Text(TEXT("升级还差 ")+N(Step.Missing)+TEXT(" 金"),M,Y+H-18,17,Coral);
            }else if(Maxed){
                D.Text(B.Types[A.Kind].Name+TEXT(" · ")+Titles[A.Kind][A.Path-1]+TEXT("   3 级已满"),M,Y+23,19,Tint);
                D.Text(Details[A.Kind][A.Path-1],M,Y+49,17,Ivory);
                Rule(D,X+14,Y+65,W-28.);
                D.Text(FString::Printf(TEXT("%.0f 伤害   %.2f 秒   %.2f 米"),B.Attack(Site),B.Cycle(Site),B.Reach(Site)/100.),M,Y+82,16,Ivory);
                D.Text(TEXT("击败 ")+N(A.Kills)+TEXT("   ·   总伤害 ")+N(FMath::RoundToInt(A.Dealt)),M,Y+107,16,Sub,false);
            }else if(Sell){
                Key(D,{X+26,Y+23},TEXT("X"),24,Coral);
                D.Left(Confirm?TEXT("确认出售"):TEXT("出售")+B.Types[A.Kind].Name,X+46,Y+23,18,Coral);
                D.Text(TEXT("+")+N(B.Refund(Site))+TEXT(" 金"),X+171,Y+23,17,Gold);
                D.Text(Confirm?TEXT("再点一次确认，返还 72%"):B.Fighting?TEXT("战中返还 72% · 需确认"):TEXT("全额退还 · 按 Z 可撤销"),M,Y+51,16,Sub,false);
            }else if(Id==Action::Close){
                Key(D,{X+37,Y+22},TEXT("Esc"),43,Sub);
                D.Text(TEXT("收起"),X+100,Y+22,18,Ivory);
            }else{
                const int Mode=Id-Action::Target;
                const TCHAR* Desc[]={TEXT("最靠近城门的敌人"),TEXT("生命上限最高的敌人"),TEXT("移动速度更快的敌人"),TEXT("敌军最集中的位置")};
                Key(D,{X+26,Y+23},TEXT("T"),24,Mint);
                D.Left(FString(Priorities[Mode])+TEXT("优先"),X+46,Y+23,18,Ivory);
                if(Mode==A.Focus)D.Text(TEXT("当前"),X+169,Y+23,16,Mint);
                const TCHAR* Aim=Mode==Cluster&&A.Kind==LightningTower?TEXT("优先串联更多敌兵"):
                    Mode==Cluster&&A.Kind==BladeTower?TEXT("瞄准能扫过更多人的方向"):Desc[Mode];
                D.Text(Aim,M,Y+52,16,Sub,false);
                if(ShowKills)D.Text(TEXT("击败 ")+N(A.Kills)+TEXT("   总伤 ")+N(FMath::RoundToInt(A.Dealt)),M,Y+78,16,Mint);
            }
        }
    }

    void Pass::LevelBadge(Pen& D,int Id,P Foot)const
    {
        using namespace UI;
        const auto& A=Towers[Id];
        const bool Chosen=Selected==Id;
        const bool Ready=!Chosen&&Offer(Id).Available();
        const P O=Foot+P(0,Chosen?20:27);
        if(O.X<-31||O.X>D.W+31||O.Y<96||O.Y>D.H-122)return;
        const double Half=Ready?33:23;
        const Box2 Rect{O.X-Half,O.Y-13,2*Half,26};
        const bool Shining=Chosen&&RaisedSite==Id&&T-RaisedAt<.75;
        const Col Tint=Shining?Dark:Chosen||Hover==Id?Ivory:C(Hues[A.Kind]);
        D.Face(Rect,Shining?Gilt:Chosen?Paint:Wash,Shining?Gold:Dark,Chosen?Gold:Mix(Dark,Tint,.56f),7,Chosen?2.:1.);
        D.Text(N(A.Rank)+TEXT("级"),O.X-(Ready?9:0),O.Y,16,Tint);
        if(Ready)ChevronUp(D,O+P(17,1),Gold,6.);
        D.ZoneAt(Rect,Action::LevelPin+Id);
    }

    void Pass::TowerWheel(Pen& D)const
    {
        using namespace UI;
        if(!Towers.IsValidIndex(Selected)||Towers[Selected].Kind<0||Casting||Compare)return;
        const WheelLayout Wheel(D,*this);
        Wheel.DrawTracks(D);
        const WheelSlot* TipSlot=nullptr;
        for(const auto& Item:Wheel.Slots){
            WheelButton(D,*this,Item);
            if(D.Over(Item.Id)&&D.HotAge>=.09)TipSlot=&Item;
        }
        if(TipSlot)WheelTip(D,*this,Wheel,*TipSlot);
    }
}
