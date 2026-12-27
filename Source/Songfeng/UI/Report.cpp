#include "Core/Session.h"
#include "UI/Symbols.h"
#include "UI/ReviewText.h"

using namespace Pine;
using namespace Pine::UI;

namespace
{
    void DrawOutcome(Pen& D,const Pass& G,double Y,double Age,bool Won)
    {
        const double X=D.CX;
        const Col Hue=Won?Gold:Coral;
        for(double S:{-1.,1.}){
            D.Wash({X+(S<0?-308.:131.),Y+51,177,1.5},Alpha(Hue,S<0?0.f:.6f),Alpha(Hue,S<0?.6f:0.f));
            Knot(D,{X+116*S,Y+52},6,Hue);
        }
        if(Won){
            for(int K=-1;K<=1;K++){
                const double U=FMath::Clamp((Age-.09*(K+1))/.25,0.,1.);
                const P O(X+60*K,Y+49.+6*FMath::Abs(K));
                const bool Lit=G.Rating()>K+1;
                const double R=(K==0?29.:23.)*(.72+.28*U+.18*sin(UE_DOUBLE_PI*U));
                Star(D,O+P(0,2),R,Lit?Brass:Dark);
                Star(D,O,R,Lit?Gold:C(0x42615B));
                if(Lit)Star(D,O-P(0,1),R*.67,Gilt);
            }
        }else Shield(D,{X,Y+52},26,Coral);
        D.Text(Won?FString(G.ChapterName())+TEXT("大捷"):FString(TEXT("城门失守")),X,Y+111,40,Ivory);
    }

    void DrawTotals(Pen& D,const Pass& G,double Y,double Age)
    {
        const double X=D.CX;
        const int Values[]={G.Lives,G.Kills,G.Leaked,G.Combos,G.Casts};
        const TCHAR* Labels[]={TEXT("剩余城防"),TEXT("累计击败"),TEXT("累计漏过"),TEXT("累计碎冰"),TEXT("陨火次数")};
        D.Face({X-485,Y+194,970,90},Pine::UI::Paint,Ink,C(0x436255));
        for(int I=0;I<5;I++){
            const double X0=X+(I-2)*194.;
            D.Text(Labels[I],X0,Y+219,17,Sub,false);
            D.Text(N(Values[I]),X0,Y+255,27,I==0?(G.End==Defeat?Coral:Gold):I==3&&G.Combos?Blue:Ivory);
            if(I)D.Box(X0-97,Y+213,1,52,Line);
        }
        Heading(D,X-481,Y+328,TEXT("全局伤害"));
        int Shares[DamageCount]{};G.DamageShares(Shares);
        double Total=0;for(double Amount:G.DamageBy)Total+=Amount;
        for(int I=0;I<DamageCount;I++){
            const double Row=Y+364+I*30.;
            const Col Dye=I==MeteorSource?C(0xFF8872):C(Hues[I]);
            Emblem(D,{X-464,Row},I,13);
            D.Left(I==MeteorSource?FString(TEXT("陨火")):G.Types[I].Name,X-436,Row,18,Ivory);
            D.Progress({X-369,Row-5,192,10},Total>0?G.DamageBy[I]/Total*(1.-exp(-Age*10.)):0.,Dye);
            D.Left(N(Shares[I])+TEXT("%"),X-161,Row,18,Dye);
            D.Text(N(FMath::RoundToInt(G.DamageBy[I])),X-71,Row,17,Sub,false);
        }
        D.Box(X-480,Y+536,438,1,Line);
        const int Combo=G.Combos-G.Opening.Combos;
        if(G.Twin()){
            for(int Entry=0;Entry<2;++Entry){
                const auto& Notes=G.Notes;
                const double Left=X-478+Entry*228.;
                D.Left(FString(Bridges[Entry])+TEXT("   ·   本波"),Left,Y+562,17,C(RouteColors[Entry]));
                D.Left(TEXT("击败 ")+N(Notes.Stopped[Entry])+TEXT("    漏过 ")+N(Notes.Breaches[Entry]),Left,Y+595,18,Notes.Breaches[Entry]?Coral:Ivory);
            }
        }else if(Combo>0){
            const int Extra=FMath::RoundToInt(G.Notes.ShatterDamage);
            D.Left(TEXT("本波霜塔协助碎冰 ")+N(Combo)+TEXT(" 次   ·   有效增伤 +")+N(Extra),X-479,Y+565,18,Blue);
            D.Left(TEXT("增伤已计入火炮和陨火，不重复累计。"),X-479,Y+596,16,Dim,false);
        }else{
            D.Left(TEXT("本波击败 ")+N(G.Kills-G.Opening.Kills)+TEXT("    ·    漏过 ")+N(G.Leaked-G.Opening.Leaked)+TEXT("    ·    陨火 ")+N(G.Casts-G.Opening.Casts),X-479,Y+565,18,Mint);
            D.Left(G.Combos?TEXT("本波未触发碎冰。"):TEXT("火炮或陨火命中减速中的敌人可触发碎冰。"),X-479,Y+596,16,Dim,false);
        }
    }

    void DrawLesson(Pen& D,const Pass& G,const Advice& Tip,bool Pending,double X,double Y)
    {
        Heading(D,X,Y+328,TEXT("本波复盘"),Mint);
        D.Left(GateDetail(G),X,Y+378,21,Coral);
        FString Evidence=TEXT("重试时可用 ")+N(G.Opening.Coins)+TEXT(" 金，备战拆塔全额返还。");
        if(Tip.Useful()){
            const auto& A=G.Opening.Towers[Tip.Site];
            const auto& Now=G.Towers[Tip.Site];
            if(Tip.Action==Adjustment::Target&&G.LostKind==3&&A.Serial==Now.Serial)
                Evidence=N(Tip.Site+1)+TEXT(" 号   ")+AttackRecord(Now.Wave);
            else if(Tip.Action==Adjustment::Target)
                Evidence=TEXT("重试时，")+N(Tip.Site+1)+TEXT(" 号")+G.Types[A.Kind].Name+TEXT("优先攻击「")+Priorities[A.Focus]+TEXT("」。");
            else if(Tip.Action==Adjustment::Build)
                Evidence=TEXT("重试时 ")+N(Tip.Site+1)+TEXT(" 号位空闲，可用 ")+N(G.Opening.Coins)+TEXT(" 金。");
            else Evidence=TEXT("重试时 ")+N(Tip.Site+1)+TEXT(" 号为 ")+N(A.Rank)+TEXT(" 级")+G.Types[A.Kind].Name+TEXT("，可用 ")+N(G.Opening.Coins)+TEXT(" 金。");
        }
        D.Left(Evidence,X,Y+416,17,Sub,false);
        D.Face({X,Y+454,462,155},C(0x18433F),Ink,C(0x3E7468),12);
        const FString Heading0=Pending?TEXT("正在推演"):Tip.Useful()?TEXT("重试建议"):TEXT("重试本波");
        D.Left(Heading0,X+21,Y+482,17,Mint);
        if(Tip.Useful())D.Tag({X+386,Y+482},Tip.Price?N(Tip.Price)+TEXT(" 金"):FString(TEXT("无需金币")),Tip.Price?Gold:Mint,114,16);
        FString Step,Detail;
        if(Pending){Step=TEXT("比较可用的布阵调整");Detail=TEXT("可以直接查看阵地或重试。");}
        else if(Tip.Useful()){Step=PlanAction(G,Tip);Detail=Predicted(Tip);}
        else if(Tip.Lives>0){Step=TEXT("先试试原阵，保留现有目标");Detail=TEXT("按原阵推演，不放陨火可剩 ")+N(Tip.Lives)+TEXT(" 点城防。");}
        else{
            Step=TEXT("回看阵地，检查火力覆盖");
            Detail=TEXT("重试会回到开战前，可全额拆塔换位。");
        }
        D.Left(Step,X+21,Y+526,22,Ivory);
        D.Left(Detail,X+21,Y+571,17,Sub,false);
    }

    void DrawVictory(Pen& D,const Pass& G,double X,double Y)
    {
        Heading(D,X,Y+328,TEXT("本波战绩"),Mint);
        if(G.Notes.BossFall>=0){
            D.Left(FString::Printf(TEXT("%.1f 秒击败巨像   ·   走完路线 %.0f%%"),G.Notes.BossFall,100.*G.Notes.BossProgress),X,Y+378,21,Gold);
        }else D.Left(TEXT("城防剩余 ")+N(G.Lives)+TEXT(" 点"),X,Y+378,21,Gold);
        D.Left(G.Lives==G.MaxLives?TEXT("五波无损，城防完好。"):TEXT("守住全部城防即可获得三星。"),X,Y+416,17,Sub,false);
        D.Face({X,Y+454,462,155},C(0x18433F),Ink,C(0x3E7468),12);
        const int Best=Standout(G);
        if(Best>=0){
            const auto& A=G.Towers[Best];
            Portrait(D,{X+57,Y+527},A.Kind,39.);
            D.Left(TEXT("本波主力   ·   ")+N(Best+1)+TEXT(" 号位"),X+116,Y+484,17,Mint);
            D.Left(TowerName(G,A),X+116,Y+524,23,Ivory);
            D.Left(TEXT("伤害 ")+N(FMath::RoundToInt(A.Wave.Damage))+TEXT("    击败 ")+N(A.Wave.Kills),X+116,Y+563,18,Sub,false);
        }else D.Text(TEXT("守住了山道，城门安然无恙。"),X+230,Y+532,20,Mint);
    }
}

void FPassSession::Report(Pen& D,const UPassProfile& Profile)
{
    DimWorld(D);
    const double X=D.CX,Y=D.CY-373;
    const bool Won=Game.End==Victory;
    Dialog(D,{X-533,Y,1066,746});
    DrawOutcome(D,Game,Y,PageAge,Won);
    const FString Msg=Won?(NewBest?FString(TEXT("刷新战绩    ")):FString(TEXT("本局得分    ")))+N(Game.Score())+TEXT("      最佳    ")+N(Profile.BestFor(Game.Chapter)):
        OrderName(Game.CurrentWave())+TEXT("    ·    ")+Game.Waves[Game.CurrentWave()].Title+TEXT("    ·    失守于 ")+FString::Printf(TEXT("%.1f 秒"),Game.Elapsed);
    D.Text(Msg,X,Y+158,20,Won?Gold:Sub);
    DrawTotals(D,Game,Y,PageAge);
    D.Box(X-9,Y+316,1,293,Line);
    if(Won)DrawVictory(D,Game,X+24,Y);
    else DrawLesson(D,Game,Lesson,Analysis.IsValid(),X+24,Y);
    Rule(D,X-484,Y+634,968);
    if(Won&&Game.Chapter+1<ChapterCount){
        IconButton(D,{X-484,Y+657,188,60},Action::Campaign,Glyph::Map,TEXT("选择关卡"));
        IconButton(D,{X-284,Y+657,202,60},113,Glyph::Redo,TEXT("再守一次"));
        IconButton(D,{X-70,Y+657,213,60},Action::Review,Glyph::Zoom,TEXT("查看阵地"));
        const bool SavedNext=!Profile.Frostford.Checkpoint.IsEmpty();
        IconButton(D,{X+155,Y+657,329,60},112,Glyph::Play,
            SavedNext?TEXT("继续寒川渡"):TEXT("前往寒川渡"),true,22);
        Key(D,{X+438,Y+687},TEXT("回车"),56,Gold);
        return;
    }
    IconButton(D,{X-484,Y+657,238,60},Action::Campaign,Glyph::Map,TEXT("选择关卡"),false,20);
    const double Lift=D.Control({X-231,Y+657,297,60},Action::Review,false,true,Mint);
    Icon(D,Glyph::Zoom,{X-186,Y+687+Lift},14,Mint);
    D.Text(TEXT("查看阵地"),X-94,Y+687+Lift,21,D.Over(Action::Review)?Gold:Ivory);
    Key(D,{X+22,Y+687+Lift},TEXT("F"),32,Mint);
    IconButton(D,{X+81,Y+657,403,60},112,Glyph::Redo,Won?TEXT("再守一次"):TEXT("重试本波"),true,22);
    Key(D,{X+430,Y+687},TEXT("回车"),56,Gold);
}
