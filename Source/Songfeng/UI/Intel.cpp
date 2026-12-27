#include "UI/Symbols.h"

namespace Pine
{
    namespace
    {
        using namespace UI;
        Box2 RosterCell(const Pen& D,const March& Wave,int Kind){
            int Active=0,Offset=0;
            for(int K=0;K<4;++K)if(Wave.Counts[K]){++Active;if(K<Kind)++Offset;}
            const double Pitch=360./FMath::Max(1,Active);
            return {D.CX-70+Pitch*Offset,23,Pitch-4,60};
        }
        FString ReadyLine(double First,double Remaining){
            if(Remaining<=0.)return TEXT("陨火开战即就绪");
            const double Gap=Remaining-First;
            if(FMath::Abs(Gap)<.05)return TEXT("陨火在首名登场时就绪");
            return Gap>0?FString::Printf(TEXT("首名登场后 %.1f 秒，陨火就绪"),Gap):
                FString::Printf(TEXT("陨火比首名登场早 %.1f 秒就绪"),-Gap);
        }
    }

    int Pass::ForecastKind(const Pen& D)const
    {
        if(Fighting||End!=Playing)return -1;
        const int K=D.HotId-Action::Intel;
        if(K>=0&&K<4&&K!=SuppressedTroop&&D.HotAge>=.095&&Waves[CurrentWave()].Counts[K])return K;
        return PinnedTroop;
    }
    void Pass::EnemyRoster(Pen& D)const
    {
        using namespace UI;
        const auto& Wave=Waves[CurrentWave()];
        const double X=D.CX;
        Key(D,{X-162,39},TEXT("Q"),25,Mint);
        D.Left(TEXT("敌情"),X-142,39,17,Mint);
        D.Left(TEXT("备战 · ")+N(Targets())+TEXT(" 名"),X-175,67,16,Sub,false);
        D.Box(X-80,31,1,44,Line);
        for(int K=0;K<4;++K)if(Wave.Counts[K]){
            const Box2 Cell=RosterCell(D,Wave,K);
            const int Id=Action::Intel+K;
            const bool Locked=PinnedTroop==K,Hot=D.Over(Id)&&K!=SuppressedTroop;
            const Col Hue=C(Uniforms[K]);
            const auto O=Cell.Center();
            D.ZoneAt(Cell,Id);
            if(Hot||Locked)D.Face(Cell,Mix(Dark,Hue,.20f),Ink,Locked?Gold:Hue,7,1.6);
            else D.FillRect(Cell,Alpha(Hue,.055f),6);
            TroopBadge(D,K,{O.X-20,O.Y},15,Hue);
            D.Text(Troops[K].Name,O.X+15,O.Y-12,16,Hot?Ivory:Hue);
            D.Text(TEXT("×")+N(Wave.Counts[K]),O.X+15,O.Y+12,18,Ivory);
            if(Locked)Knot(D,{O.X,Cell.Y+Cell.H},5,Gilt);
        }
    }

    void Pass::IntelPanel(Pen& D,int Kind)const
    {
        using namespace UI;
        const March& Wave=Waves[CurrentWave()];
        const auto& Unit=Troops[Kind];
        const auto Origin=RosterCell(D,Wave,Kind).Center();
        const Col Tint=C(Uniforms[Kind]);
        const bool Pinned=PinnedTroop==Kind;
        const bool Fatal=Unit.Loss>=Lives;
        constexpr double W=426;
        const double Extra=Twin()?38.:0.,H=221+Extra;
        double Y=105;
        double X=Origin.X-W*.5;
        if(Pinned){
            // Dock out of the way of the upper pass. When zoomed, prefer the
            // side covering the fewest pads, including any open tower menu.
            const auto Obstruction=[&](double Left){
                int Score=0;
                for(const auto& Zone:D.Zones){
                    const Box2& Z=Zone.Bounds;
                    if(Z.X+Z.W<Left-6||Z.X>Left+W+6||Z.Y+Z.H<Y-8||Z.Y>Y+H+8)continue;
                    if(Zone.Id>=Action::Site&&Zone.Id<Action::Site+Sites.Num())Score+=1;
                    else if(Zone.Circle||Zone.Id==Action::Close||(Zone.Id>=Action::Purchase&&Zone.Id<Action::Purchase+TowerCount))Score+=20;
                }
                return Score;
            };
            const double Left=D.CX-780.,Right=D.CX+780.-W;
            if(Twin()){
                // Keep both bridge labels in view. Prefer the clearing below
                // the gate, but move away from a wheel if the player zooms in.
                const double Low=D.H-H-172.;
                int BestScore=MAX_int32;
                double BestY=105;
                for(P Corner:{P(Right,Low),P(Right,105),P(Left,105),P(Left,Low)}){
                    Y=Corner.Y;
                    int Score=Obstruction(Corner.X);
                    for(int E=0;E<2;++E){
                        const P Q=D.Project(At(Locate(305.,E),28.))-P(0,77.);
                        if(Q.X>Corner.X-59&&Q.X<Corner.X+W+59&&Q.Y>Y-25&&Q.Y<Y+H+25)Score+=3;
                    }
                    if(Score<BestScore){BestScore=Score;X=Corner.X;BestY=Y;}
                }
                Y=BestY;
            }else{
                const int LeftScore=Obstruction(Left);
                if(D.Zoomed)Y=168;
                X=Obstruction(Right)<LeftScore?Right:Left;
                if(X==Left)Y=105;
            }
        }else D.Polygon({{Origin.X-12,Y+1},{Origin.X,Y-12},{Origin.X+12,Y+1}},Brass);
        const Box2 Box{X,Y,W,H};
        Card(D,Box,Pinned);
        TroopBadge(D,Kind,{X+34,Y+32},23,Tint);
        D.Left(Unit.Name+TEXT("  × ")+N(Wave.Counts[Kind]),X+68,Y+33,23,Tint);
        const Col Warn=Fatal?Coral:Ivory;
        D.Text(Fatal?TEXT("闯入即失守"):TEXT("每名闯入"),X+270,Y+32,16,Warn);
        Shield(D,{X+339,Y+32},13,Warn);
        D.Left(TEXT("−")+N(Unit.Loss),X+359,Y+32,20,Warn);
        Rule(D,X+18,Y+60,W-36);
        const double AtSec=Wave.FirstTime[Kind];
        const FString Times=FString::Printf(TEXT("%.1f 秒"),AtSec);
        const double Centers[]={58,166,270,367};
        const TCHAR* Labels[]={TEXT("首名顺序"),TEXT("首次登场"),TEXT("生命"),TEXT("弩箭减伤")};
        const FString Values[]={TEXT("第 ")+N(Wave.FirstOrder[Kind])+TEXT(" 名"),Times,N(FMath::RoundToInt(Unit.Health*Wave.Scale)),N(FMath::RoundToInt(Unit.Armor*100))+TEXT("%")};
        for(int I=0;I<4;++I){
            D.Text(Labels[I],X+Centers[I],Y+83,16,Sub,false);
            D.Text(Values[I],X+Centers[I],Y+110,20,I==1?Gold:Ivory);
            if(I>0)D.Box(X+(Centers[I]+Centers[I-1])*.5,Y+76,1,42,Line);
        }
        if(Twin()){
            const int FirstGate=Wave.Entry(Wave.FirstOrder[Kind]-1);
            for(int Entry=0;Entry<2;++Entry){
                const int Count=Wave.ByBridge[Entry][Kind];
                const Col Hue=Count?C(RouteColors[Entry]):Dim;
                const double Left=X+19+Entry*198;
                D.FillRect({Left,Y+134,188,32},Alpha(Hue,.088f),6);
                D.Left(FString(Bridges[Entry])+TEXT("   × ")+N(Count),Left+13,Y+150,17,Hue);
                if(FirstGate==Entry)D.Text(TEXT("首发"),Left+152,Y+150,15,Ivory);
            }
        }
        const TCHAR* Tactics[]={
            TEXT("步兵常成群经过弯道，火炮可优先打密集处。"),
            TEXT("疾行会超过前排，连弩选「快兵」优先。"),
            TEXT("甲兵抵挡普通弩箭，火炮和破甲弩更有效。"),
            TEXT("生命降至 43% 时加速 32%，主塔可选「强敌」。")};
        D.Left(Tactics[Kind],X+20,Y+Extra+147,16,Ivory,false);
        D.FillRect({X+13,Y+Extra+168,W-26,40},Alpha(Ink,.91f),6);
        Emblem(D,{X+35,Y+Extra+188},MeteorSource,13);
        D.Left(ReadyLine(AtSec,CD),X+56,Y+Extra+188,16,CD<=AtSec?Mint:Gold);
        D.Text(Pinned?TEXT("右键收起"):TEXT("点击固定"),X+365,Y+Extra+188,15,Dim,false);
    }
}
