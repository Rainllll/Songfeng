#include "Core/Session.h"
#include "UI/Symbols.h"
using namespace Pine;
using namespace Pine::UI;
namespace
{
    void TowerBook(Pen& D,const Pass& B,int I,double X,double Y)
    {
        // Preview data comes from the same rules as the upgrade and combat paths.
        for(int K=0;K<TowerCount;K++){
            Box2 Box{X,Y+83.*K,309,76};
            const auto& T=B.Types[K];
            Col Tint=C(Hues[K]);
            double Y0=Box.Center().Y+D.Control(Box,Action::GuideTower+K,false,true,Tint,K==I);
            Portrait(D,{X+44,Y0},K,31);
            D.Left(T.Name,X+91,Y0-15,22,Tint);
            D.Left(T.Role,X+91,Y0+16,17,Ivory,false);
            Coin(D,{X+226,Y0-14},11);
            D.Left(N(T.Cost),X+244,Y0-14,20,Gold);
            if(K==I)D.Box(X+2,Y0-25,4,50,Tint);
        }
        const double L=X+345;
        const auto& W=B.Types[I];Col Hue=C(Hues[I]);
        const TCHAR* Notes[]={TEXT("弯道外侧能多射几轮。遇到疾行，切换为快兵优先。"),
            TEXT("选密集优先。让霜塔先减速，再轰击成群的敌人。"),
            TEXT("让射程与火炮重叠，减速后再用陨火触发碎冰。"),
            TEXT("优先选密集。两路靠近时，雷电能跳到另一条路。"),
            TEXT("对准长直道。飞轮沿原路折返，去回各能命中一次。")};
        Emblem(D,{L+21,Y+22},I,21);
        D.Left(W.Name,L+63,Y+22,28,Hue);
        D.Left(Notes[I],L+166,Y+24,18,Ivory,false);
        Rule(D,L,Y+62,682);
        const TCHAR* Heads[]={TEXT("阶段"),TEXT("花费"),TEXT("每击伤害"),TEXT("间隔"),TEXT("射程")};
        const double Off[]={58,197,334,486,623};
        for(int K=0;K<5;K++)D.Text(Heads[K],L+Off[K],Y+91,17,Sub,false);
        const TCHAR* Levels[]={TEXT("1 级"),TEXT("2 级"),Titles[I][0],Titles[I][1]};
        for(int K=0;K<4;K++){
            const int Rank=FMath::Min(MaxTowerLevel,K+1),Branch=K<2?0:K-1;
            double Y0=Y+136+K*50.;
            D.Cut({L,Y0-22,682,44},5,Alpha(Hue,K%2?.023f:.061f),Alpha(Hue,K%2?.023f:.061f));
            D.Text(Levels[K],L+Off[0],Y0,19,K<2?Ivory:K==2?Gold:Mint);
            D.Text(N(B.LevelFee(I,Rank))+TEXT(" 金"),L+Off[1],Y0,19,Gold);
            D.Text(FString::Printf(TEXT("%.0f"),B.PowerFor(I,Rank,Branch)),L+Off[2],Y0,19,Ivory);
            D.Text(FString::Printf(TEXT("%.2f 秒"),B.CycleFor(I,Rank)),L+Off[3],Y0,19,Ivory);
            D.Text(FString::Printf(TEXT("%.2f 米"),B.RangeFor(I,Rank)/100.),L+Off[4],Y0,19,Ivory);
        }
        D.Left(TEXT("3 级专精    ·    二选一"),L+3,Y+345,18,Sub,false);
        for(int K=0;K<2;K++){
            double X0=L+K*343.+3;
            Col Dye=K?Mint:Gold;
            Key(D,{X0+15,Y+386},K?TEXT("I"):TEXT("U"),29,Dye);
            D.Left(Titles[I][K],X0+43,Y+386,21,Dye);
            D.Left(Details[I][K],X0+107,Y+386,18,Ivory,false);
        }
    }
    void EnemyBook(Pen& D,const Pass& B,double X,double Y)
    {
        const TCHAR* Advice[]={TEXT("火炮轰击密集处"),TEXT("连弩设为快兵优先"),
            TEXT("用破甲弩或火炮"),TEXT("生命低于 43% 会狂暴")};
        for(int K=0;K<4;K++){
            double X0=X+K*260.;
            const auto& A=B.Troops[K];
            Col Hue=C(Uniforms[K]);
            D.Face({X0,Y,248,122},Mix(Dark,Hue,.068f),Dark,Mix(Dark,Hue,.32f));
            TroopBadge(D,K,{X0+41,Y+43},29,Hue);
            D.Left(A.Name,X0+84,Y+27,22,Hue);
            D.Left(TEXT("城防 −")+N(A.Loss)+TEXT("   赏金 ")+N(A.Reward),X0+84,Y+59,17,Sub,false);
            D.Text(Advice[K],X0+124,Y+95,18,Ivory);
        }
        const double Off[]={123,333,472,612,752,927};
        D.Text(TEXT("波次"),X+Off[0],Y+169,18,Sub,false);
        for(int K=0;K<4;K++)D.Text(B.Troops[K].Name,X+Off[K+1],Y+169,18,C(Uniforms[K]));
        D.Text(TEXT("守关奖励"),X+Off[5],Y+169,18,Gold);
        for(int K=0;K<B.Waves.Num();K++){
            const auto& Wave=B.Waves[K];
            bool Current=!B.Preview&&B.End==Playing&&B.CurrentWave()==K;
            double Y0=Y+216.+K*44.;
            Col Row=Current?Alpha(Mint,.13f):Alpha(Ivory,K%2?.018f:.055f);
            D.Cut({X,Y0-20,1028,40},4,Row,Row);
            if(Current)Knot(D,{X+17,Y0},6,Mint);
            D.Text(OrderName(K)+TEXT("    ")+Wave.Title,X+Off[0],Y0,18,Current?Mint:Ivory);
            for(int J=0;J<4;J++){
                const int Count=Wave.Counts[J];
                const double CX=X+Off[J+1];
                if(Count&&B.Twin()){
                    D.Text(N(Wave.ByBridge[0][J]),CX-22,Y0,19,C(RouteColors[0]));
                    D.Text(TEXT("/"),CX,Y0,16,Dim);
                    D.Text(N(Wave.ByBridge[1][J]),CX+22,Y0,19,C(RouteColors[1]));
                }else D.Text(Count?N(Count):FString(TEXT("—")),CX,Y0,19,Count?Ivory:Dim);
            }
            D.Text(TEXT("+ ")+N(Wave.Bonus)+TEXT(" 金"),X+Off[5],Y0,18,Gold);
        }
    }
    void ControlBook(Pen& D,double X,double Y){
        const TCHAR* Headers[]={TEXT("布置防线"),TEXT("调度战斗"),TEXT("视角与菜单")};
        const TCHAR* Codes[][6]={{TEXT("点 ＋"),TEXT("1 到 5"),TEXT("U / I"),TEXT("T"),TEXT("X"),TEXT("Z / Y")},
            {TEXT("空格"),TEXT("G"),TEXT("按住 Shift"),TEXT("E"),TEXT("Tab"),TEXT("R")},
            {TEXT("滚轮"),TEXT("按住中键"),TEXT("W A S D"),TEXT("F"),TEXT("H / F1"),TEXT("Esc")}};
        const TCHAR* Info[][6]={{TEXT("选塔并查看覆盖路长"),TEXT("选塔后可连续放置"),TEXT("升级或选专精，悬停预览"),TEXT("轮盘四个图标切换目标"),TEXT("点铜钱出售所选塔楼"),TEXT("备战时撤销或重做")},
            {TEXT("开战或战术暂停"),TEXT("切换 1 倍和 2 倍速"),TEXT("临时加速至 4 倍"),TEXT("瞄准，左键施放陨火"),TEXT("对比总伤害与碎冰助攻"),TEXT("战中重试本波")},
            {TEXT("围绕光标缩放"),TEXT("放大后拖动画面"),TEXT("移动放大后的视角"),TEXT("回全景或在战报看阵地"),TEXT("打开或关闭图鉴"),TEXT("取消选择或打开菜单")}};
        for(int I=0;I<3;I++){
            double X0=X+351.*I;
            Col Hue=I==0?Gold:I==1?Mint:Blue;
            Heading(D,X0+1,Y+24,Headers[I],Hue);
            Rule(D,X0,Y+57,325);
            for(int K=0;K<6;K++){
                double Y0=Y+98+53*K;
                D.Face({X0,Y0-18,104,36},Pine::UI::Paint,Dark,Mix(Dark,Hue,.31f),6);
                D.Text(Codes[I][K],X0+52,Y0,17,Hue);
                D.Left(Info[I][K],X0+120,Y0,18,Ivory,false);
            }
        }
    }
}
void FPassSession::Manual(Pen& D)
{
    DimWorld(D);
    const double X=D.CX-560,Y=D.CY-365,L=X+46;
    Dialog(D,{X,Y,1120,730});
    Icon(D,Glyph::Book,{L+21,Y+58},19,Gold);
    D.Left(TEXT("布防图鉴"),L+63,Y+58,32,Ivory);
    D.Left(FString(Game.ChapterName())+TEXT("   ·   守住五波过关，城防无损可获三星"),L+261,Y+60,18,Mint,false);
    D.Button({X+906,Y+32,168,52},110,TEXT("Esc    返回"),false,true,19);
    const TCHAR* Names[]={TEXT("塔楼与专精"),Game.Twin()?TEXT("双桥敌情"):TEXT("山道敌情"),TEXT("操作指南")};
    for(int I=0;I<3;I++){
        Box2 A{L+I*346.,Y+111,336,55};
        const bool Chosen=BookIndex==I;
        double Y0=A.Center().Y+D.Control(A,Action::BookTab+I,false,true,Gold,Chosen);
        D.Text(Names[I],A.Center().X,Y0,21,Chosen?Gold:Ivory);
        if(Chosen){
            Knot(D,{A.X+62,Y0},6,Gold);Knot(D,{A.X+A.W-62,Y0},6,Gold);
            D.Box(A.X+28,A.Y+A.H-4,A.W-56,3,Gold);
        }
    }
    if(BookIndex==0)TowerBook(D,Game,FMath::Clamp(ReaderTower,0,TowerCount-1),L,Y+202);
    else if(BookIndex==1)EnemyBook(D,Game,L,Y+202);
    else ControlBook(D,L,Y+202);
    Rule(D,L,Y+640,1028);
    if(BookIndex==0){
        if(ReaderTower==LightningTower){
            Emblem(D,{L+18,Y+677},LightningTower,17);
            D.Left(TEXT("引雷    1 级最多击中 3 人，2 级起 4 人。每次跳跃保留 73% 伤害。"),L+56,Y+677,18,C(Hues[LightningTower]),false);
        }else if(ReaderTower==BladeTower){
            Emblem(D,{L+18,Y+677},BladeTower,17);
            D.Left(TEXT("回刃    表中是单程伤害，只受一半护甲影响。选密集可优先扫过更多敌兵。"),L+56,Y+677,18,C(Hues[BladeTower]),false);
        }else{
            Emblem(D,{L+18,Y+677},MeteorSource,17);
            D.Left(TEXT("碎冰    火炮或陨火命中减速的敌人，额外造成 ")+N(FMath::RoundToInt(Game.Bonus*100))+TEXT("% 伤害。"),L+56,Y+677,19,Blue,false);
        }
    }else if(BookIndex==1){
        Shield(D,{L+18,Y+677},16,Gold);
        if(Game.Twin()){
            D.Left(TEXT("北桥"),L+56,Y+677,19,Gold);
            D.Left(TEXT("/"),L+108,Y+677,18,Sub);
            D.Left(TEXT("南桥"),L+133,Y+677,19,Blue);
            D.Left(TEXT("按两桥分别统计。南桥更短，备战按 Q 查看出兵顺序。"),L+200,Y+677,19,Ivory,false);
        }else D.Left(TEXT("备战按 Q 轮看出兵时间和闯关代价。巨像闯入会直接失守。"),L+56,Y+677,19,Gold,false);
    }else D.Left(TEXT("Q  敌情预告      右键取消选择      M  静音      N  飘字      V  画质      F11  全屏"),L+4,Y+677,18,Sub,false);
    D.Text(BookIndex==0?TEXT("上下选塔    左右翻页"):TEXT("左右方向键翻页"),X+978,Y+677,17,Dim,false);
}
