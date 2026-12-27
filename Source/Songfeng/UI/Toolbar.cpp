#include "UI/Symbols.h"
namespace Pine
{
    namespace
    {
        using namespace UI;
        void History(Pen& D,Box2 A,int Id,bool Back,bool Available){
            const double Y=A.Center().Y+D.Control(A,Id,false,Available,Mint);
            Col Hue=Available?(D.Over(Id)?Gold:Ivory):Dim;
            Icon(D,Back?Glyph::Undo:Glyph::Redo,{A.X+22,Y},10.5,Hue);
            D.Text(Back?TEXT("撤销"):TEXT("重做"),A.X+57,Y,18,Hue);
            Key(D,{A.X+96,Y},Back?TEXT("Z"):TEXT("Y"),23,Hue);
        }
        void BuildButton(Pen& D,const Pass& B,Box2 A,int I){
            const auto& W=B.Types[I];
            const bool Active=B.Armed&&B.Shop==I;
            const bool Preview=B.SiteMenu>=0&&I==B.VisibleKind();
            const bool Enough=B.Coins>=W.Cost;
            const int Id=20+I;
            const Col Hue=C(Hues[I]);
            double X=A.X,Y=A.Y+D.Control(A,Id,false,true,Hue,Active||Preview);
            if(!Enough&&!Active)D.Cut({X+2,Y+2,A.W-4,A.H-4},8,Alpha(Dark,.35f),Alpha(Dark,.60f));
            D.Wash({X+5,Y+6,84,68},Alpha(Hue,Active?.15f:.05f),Alpha(Hue,0));
            Portrait(D,P(X+45,Y+40-2.*D.HoverFade(Id)),I,35.);
            if(!Enough)D.Dot(P(X+45,Y+40),34,Alpha(Dark,.34f),12);
            D.Left(W.Name,X+94,Y+25,25,Active||D.Over(Id)?Hue:Ivory);
            Coin(D,{X+171,Y+25},10.5);
            D.Left(N(W.Cost),X+189,Y+25,22,Enough?Gold:Coral);
            Key(D,{X+A.W-25,Y+24},N(I+1),26,Hue);
            D.Left(W.Role,X+94,Y+57,18,Enough?Sub:Dim,false);
            if(!Enough)D.Text(TEXT("差 ")+N(W.Cost-B.Coins),X+A.W-38,Y+57,16,Coral);
            else if(Active)Icon(D,Glyph::Mark,{X+A.W-25,Y+57},11,Hue);
            if(Active||Preview){
                D.Box(X+12,Y+A.H-4,A.W-24,3,Hue);
                D.Polygon({{X+122,Y},{X+138,Y-7},{X+154,Y}},Hue);
            }
        }
    }

    void Pass::Toolbar(Pen& D)const
    {
        using namespace UI;
        const double L=D.CX-780,Y=D.H-107;
        if(!Fighting){
            History(D,{L,Y-60,116,40},28,true,!Undo.IsEmpty());
            History(D,{L+122,Y-60,116,40},Action::Redo,false,!Redo.IsEmpty());
        }
        Card(D,{L,Y-10,975,100});
        for(int I=0;I<3;I++)BuildButton(D,*this,{L+10+I*321.,Y,313,80},I);

        Card(D,{L+988,Y-10,572,100});
        const bool Ready=Fighting&&CD<=0;
        Box2 Skill{L+998,Y,202,80};
        const Col Flame=C(0xFF9560);
        const double V0=Y+D.Control(Skill,26,false,true,Flame,Casting);
        D.Dot({Skill.X+38,V0+40},29,Ready?C(0x602B22):Dark,14);
        Emblem(D,{Skill.X+38,V0+40},3,22);
        if(!Ready)D.Dot({Skill.X+38,V0+40},27,Alpha(Dark,.49f),14);
        if(CD>0)D.Progress({Skill.X+12,V0+72,178,3.5},1.-CD/SkillDelay,Flame);
        D.Left(Casting?TEXT("瞄准中"):TEXT("陨火"),Skill.X+78,V0+24,22,Ready?Gold:Sub);
        Key(D,{Skill.X+177,V0+23},TEXT("E"),24,Ready?Gold:Dim);
        D.Left(!Fighting?(CD>0?N(FMath::CeilToInt(CD))+TEXT(" 秒后就绪"):FString(TEXT("开战就绪"))):Casting?TEXT("右键取消"):Ready?TEXT("点击瞄准"):
            N(FMath::CeilToInt(CD))+TEXT(" 秒后就绪"),Skill.X+77,V0+55,17,Ready?Ivory:Dim,false);

        Box2 Speed{L+1209,Y,109,80};
        const double V1=Y+D.Control(Speed,27,false,true,Mint,Fast||Sprint);
        bool Slow=Casting&&Fighting&&!Hold;
        FString Scale=Slow?TEXT("0.32×"):Sprint&&Fighting&&!Hold?TEXT("4×"):Fast?TEXT("2×"):TEXT("1×");
        D.Text(Scale,Speed.Center().X,V1+24,26,Fast||Sprint?Mint:Ivory);
        D.Text(Slow?TEXT("瞄准减速"):Sprint&&Fighting&&!Hold?TEXT("松开还原"):TEXT("G  倍速"),Speed.Center().X,V1+55,16,Sub,false);

        const bool Waiting=Fighting&&!Hold,Warn=!Fighting&&T<ConfirmStart;
        Box2 Start{L+1327,Y,223,80};
        const Col Dye=Warn?Coral:Waiting?C(0xB4E9D7):Gold;
        double V2=Y+D.Control(Start,25,true,true,Dye);
        Icon(D,Waiting?Glyph::Pause:Glyph::Play,{Start.X+31,V2+40},15,Dark);
        FString Caption=Fighting?(Hold?TEXT("继续战斗"):TEXT("战术暂停")):Warn?FString(TEXT("确认开战")):OrderName(Round)+TEXT(" 开战");
        D.Text(Caption,Start.X+129,V2+26,23,Dark);
        D.Text(Warn?TEXT("尚未建塔"):TEXT("空格键"),Start.X+129,V2+56,16,Ink,false);
        if(Warn)D.Progress({Start.X+13,Y+71,197,4},(ConfirmStart-T)/2.5,Lacquer);
    }
}
