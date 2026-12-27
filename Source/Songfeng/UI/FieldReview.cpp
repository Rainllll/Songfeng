#include "Core/Session.h"
#include "UI/Symbols.h"
#include "UI/ReviewText.h"
using namespace Pine;
using namespace Pine::UI;

namespace
{
    void Beacon(Pen& D,P Head,double Time,Col Tint)
    {
        const double Drift=3.*sin(Time*4.);
        const P Top=Head-P(0,24+Drift);
        D.Polygon({Top+P(-13,0),Top+P(13,0),Top+P(0,15)},Ink);
        D.Polygon({Top+P(-10,1),Top+P(10,1),Top+P(0,12)},Tint);
        D.Dot(Top-P(0,9),6,Ink,4);
        D.Dot(Top-P(0,9),4,Tint,4);
    }
    void PadLabel(Pen& D,const Pass& B,int I,int Active,int Suggested)
    {
        const auto& A=B.Towers[I];
        const P Foot=D.Project(At(B.Sites[I],23));
        const P Head=D.Project(At(B.Sites[I],A.Kind<0?30.:TowerHeight(A.Kind)+12.));
        const double End=FMath::Min(Foot.Y+(A.Kind<0?0.:29.),D.H-155.);
        const bool Picked=I==Active,Flagged=I==Suggested;
        const Col Tint=Flagged?Gold:Picked?Mint:A.Kind>=0?C(Hues[A.Kind]):Sub;
        if(Picked||Flagged){
            const P O=Foot+P(0,-4);
            const double Radius=(D.Project(At(B.Sites[I]+P(130,0),23))-Foot).Size();
            const auto Point=[&](double A0){return O+Ray(A0)*P(Radius,Radius*.72);};
            for(int J=0;J<32;J++){
                const P First=Point(J*Tau/32.),Last=Point((J+1)*Tau/32.);
                D.Stroke(First,Last,6.,Alpha(Ink,.72f));
                D.Stroke(First,Last,3.,Tint);
            }
            if(Flagged)Beacon(D,Head,D.Now,Gold);
        }
        const FString Word0=N(I+1)+TEXT(" 号")+(A.Kind>=0?TEXT(" · ")+N(A.Rank)+TEXT(" 级"):FString());
        const double Half=A.Kind>=0?54.:31.;
        D.Face({Foot.X-Half,End-16,2*Half,32},Picked?C(0x205048):Ink,Dark,Picked||Flagged?Tint:C(0x4C6F65),7,Picked?2.:1.);
        D.Text(Word0,Foot.X,End,16,Tint);
        const double Top=FMath::Max(96.,FMath::Min(Head.Y-20,End-27));
        D.ZoneAt({Foot.X-56,Top,112,End+20-Top},Action::ReviewSite+I);
    }
    void Detail(Pen& D,const Pass& Game,const Pass& View,const Advice& Tip,int Index,bool Opening,double L,double Y)
    {
        if(!View.Towers.IsValidIndex(Index)){
            D.Left(TEXT("点击塔位查看本波表现"),L+32,Y+58,22,Ivory);
            return;
        }
        const auto& A=View.Towers[Index];
        const auto& Now=Game.Towers[Index];
        const bool Matching=A.Kind>=0&&A.Serial==Now.Serial;
        if(A.Kind>=0)Portrait(D,{L+61,Y+58},A.Kind,40);
        else{
            D.Dot({L+61,Y+58},34,Dark,12);
            D.Text(TEXT("＋"),L+61,Y+57,34,Gold);
        }
        const FString Label=N(Index+1)+TEXT(" 号位   ")+TowerName(View,A);
        D.Left(Label,L+122,Y+38,21,Ivory);
        FString Line0=A.Kind>=0?FString(Priorities[A.Focus])+TEXT("优先    ·    投入 ")+N(A.Value)+TEXT(" 金"):FString(TEXT("此处未建塔"));
        const auto& Start=Game.Opening.Towers[Index];
        const bool Swapped=Start.Serial!=Now.Serial;
        if(Swapped){
            if(Opening)Line0=Now.Kind<0?FString(TEXT("战中已出售，重试会恢复")):
                (A.Kind<0?TEXT("战中新建"):TEXT("战中换建为"))+Game.Types[Now.Kind].Name;
            else Line0=Start.Kind<0?FString(TEXT("重试时此处为空位")):
                TEXT("重试恢复  ")+TowerName(Game,Start);
        }
        D.Left(Line0,L+122,Y+78,17,A.Kind>=0?C(Hues[A.Kind]):Sub,false);
        D.Box(L+418,Y+21,1,73,Line);
        const double U=L+445;
        if(Matching||(Opening&&Swapped&&A.Kind>=0&&Index<SiteCount)){
            const auto& W=Matching?Now.Wave:Game.Notes.PreSale[Index];
            D.Left((Matching?TEXT("本波伤害 "):TEXT("原塔伤害 "))+N(FMath::RoundToInt(W.Damage))+TEXT("    击败 ")+N(W.Kills),U,Y+37,19,Ivory);
            FString Secondary;
            if(A.Kind==2)
                Secondary=TEXT("助碎冰 ")+N(W.Assists)+TEXT(" 次    增伤 +")+N(FMath::RoundToInt(W.Boost));
            else if(Game.Waves[Game.CurrentWave()].Counts[3])Secondary=AttackRecord(W);
            else Secondary=TEXT("累计伤害 ")+N(FMath::RoundToInt(Matching?Now.Dealt:A.Dealt+W.Damage))+TEXT("    击败 ")+N(Matching?Now.Kills:A.Kills+W.Kills);
            D.Left(Secondary,U,Y+77,17,A.Kind==2?Blue:Sub,false);
        }else{
            D.Left(Opening?TEXT("开战时此处为空位"):TEXT("没有在场的塔"),U,Y+37,19,Ivory);
            D.Left(Opening&&Now.Kind>=0?TEXT("切到「失守时」查看战中建塔表现。"):TEXT("空位不计入本波塔伤害。"),U,Y+77,16,Sub,false);
        }
        D.Box(L+790,Y+21,1,73,Line);
        const double Z=L+817;
        if(Game.End==Victory){
            const int Combos=Game.Combos-Game.Opening.Combos;
            if(Combos){
                D.Left(TEXT("本波碎冰 ")+N(Combos)+TEXT(" 次    ·    有效增伤 +")+N(FMath::RoundToInt(Game.Notes.ShatterDamage)),Z,Y+37,19,Blue);
                D.Left(TEXT("助攻归最后施加减速的霜塔，增伤已计入对应攻击。"),Z,Y+77,17,Sub,false);
            }else{
                const FString Detail0=Game.Notes.BossFall>=0?
                    FString::Printf(TEXT("第 %.1f 秒击败巨像   ·   距城门还剩 %.0f%% 路程"),Game.Notes.BossFall,100.*(1.-Game.Notes.BossProgress)):
                    TEXT("本波漏过 ")+N(Game.Leaked-Game.Opening.Leaked)+TEXT(" 名敌人");
                D.Left(Detail0,Z,Y+37,19,Gold);
                const FString Last=Matching?TEXT("该塔对巨像造成 ")+N(FMath::RoundToInt(Now.Wave.BossDamage))+TEXT(" 点伤害，包含溅射和持续伤害。"):
                    TEXT("本波击败 ")+N(Game.Kills-Game.Opening.Kills)+TEXT(" 名敌人。");
                D.Left(Last,Z,Y+77,17,Sub,false);
            }
        }else if(Tip.Useful()){
            D.Left(TEXT("建议    ")+PlanAction(Game,Tip),Z,Y+37,19,Gold);
            D.Left(TEXT("重试可用 ")+N(Game.Opening.Coins)+TEXT(" 金    ·    ")+(Tip.Price?TEXT("需要 ")+N(Tip.Price)+TEXT(" 金"):FString(TEXT("无需金币"))),Z,Y+77,17,Sub,false);
        }else{
            D.Left(GateDetail(Game),Z,Y+37,19,Coral);
            D.Left(TEXT("重试可用 ")+N(Game.Opening.Coins)+TEXT(" 金，可全额拆塔。"),Z,Y+77,17,Sub,false);
        }
    }
}

void FPassSession::DrawFieldReview(Pen& D)const
{
    if(!ReviewField)return;
    const auto& B=*ReviewField;
    const bool Loss=Game.End==Defeat;
    const double L=D.CX-780;
    const int Hovered=D.HotId-Action::ReviewSite;
    const int Shown=B.Sites.IsValidIndex(Hovered)?Hovered:ReviewSite;
    for(int I=0;I<B.Sites.Num();++I)PadLabel(D,B,I,Shown,Lesson.Site);

    Card(D,{L,16,445,70});
    Icon(D,Glyph::Zoom,{L+36,51},16,Gold);
    D.Left(TEXT("阵地回看"),L+66,51,23,Ivory);
    D.Box(L+183,34,1,35,Line);
    D.Left(OrderName(Game.CurrentWave())+TEXT("  ·  ")+Game.Waves[Game.CurrentWave()].Title,L+207,51,19,Sub);
    if(Loss){
        Card(D,{D.CX-205,16,410,70});
        const auto Mode=[&](double X,int Id,const TCHAR* Text,bool Selected){
            const double Lift=D.Control({X,25,191,51},Id,false,true,Mint,Selected);
            D.Text(Text,X+95,51+Lift,20,Selected?Mint:Ivory);
        };
        Mode(D.CX-195,Action::FinalView,TEXT("失守时"),!ReviewingStart);
        Mode(D.CX+4,Action::RetryView,TEXT("重试时"),ReviewingStart);
    }
    const double StatusX=D.CX+220;
    Card(D,{StatusX,16,288,70});
    Shield(D,{StatusX+33,51},19,B.Lives?Mint:Coral);
    D.Left(TEXT("城防"),StatusX+62,36,16,Sub,false);
    D.Left(N(B.Lives)+TEXT(" / ")+N(B.MaxLives),StatusX+62,62,21,B.Lives?Ivory:Coral);
    D.Box(StatusX+151,33,1,36,Line);
    Coin(D,{StatusX+184,51},17);
    D.Left(TEXT("金币"),StatusX+211,36,16,Sub,false);
    D.Left(N(B.Coins),StatusX+211,62,22,Gold);
    const Box2 Back{D.CX+524,17,256,63};
    const double Offset=D.Control(Back,Action::ReviewBack);
    Key(D,{Back.X+47,Back.Y+32+Offset},TEXT("Esc"),52,Gold);
    D.Text(TEXT("返回战报"),Back.X+156,Back.Y+32+Offset,21,Ivory);
    const double Y=D.H-132.;
    Card(D,{L,Y,1560,116});
    Detail(D,Game,B,Lesson,Shown,ReviewingStart,L,Y);
    if(Loss){
        const bool Inspect=B.Sites.IsValidIndex(ReviewSite);
        IconButton(D,{L+1308,Y+23,228,68},112,Glyph::Redo,Inspect?TEXT("定位重试"):TEXT("重试本波"),true,21);
        D.Banner(Inspect?TEXT("点击塔位选中    ·    定位重试将打开 ")+N(ReviewSite+1)+TEXT(" 号位，不自动花费金币"):FString(TEXT("点击塔位查看详情，回看不会改变布阵")),Ivory,Y-37,566);
    }else{
        D.Banner(TEXT("移到塔上查看战绩    ·    点击可锁定    ·    Esc 返回"),Ivory,Y-37,523);
    }
}
void FPassSession::DrawRetryHint(Pen& D)const
{
    if(!Game.Towers.IsValidIndex(RetrySite)||Time>RetryUntil||Game.Fighting||Game.End!=Playing||Game.PinnedTroop>=0)return;
    if(Game.Selected==RetrySite||Game.SiteMenu==RetrySite){
        // Illuminate the actual button without changing its size or hit region.
        for(const auto& Zone:D.Zones)if(Zone.Id==RetryButton){
            const auto& R=Zone.Bounds;
            const double Pulse=.5+.5*sin(Time*5.);
            const Col Hue=Alpha(Gilt,float(.68+.32*Pulse));
            if(Zone.Circle){
                const double Radius=R.W*.5+3.+Pulse*1.5;
                D.Ring(R.Center(),Radius,5.,Alpha(Ink,.7f));
                D.Ring(R.Center(),Radius,2.6,Hue);
            }else{
                const P Pin=R.Center()-P(0,R.H*.5+7.-2.*Pulse);
                D.Polygon({Pin+P(-9,-7),Pin+P(9,-7),Pin+P(0,3)},Gold);
                for(double U:{-1.,1.})for(double V0:{-1.,1.}){
                    const P O=R.Center()+P(U*(R.W*.5+2.),V0*(R.H*.5+2.));
                    D.Stroke(O,O-P(U*19.,0),3.,Hue);
                    D.Stroke(O,O-P(0,V0*19.),3.,Hue);
                }
            }
            return;
        }
        return;
    }
    if(D.Zoomed||Game.Hover==RetrySite||Game.Selected>=0||Game.SiteMenu>=0)return;
    const auto& A=Game.Towers[RetrySite];
    const auto P0=D.Project(At(Game.Sites[RetrySite],A.Kind<0?35.:TowerHeight(A.Kind)+10.));
    Beacon(D,P0,Time,Gold);
}
