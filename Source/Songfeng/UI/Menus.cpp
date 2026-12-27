#include "Core/Session.h"
#include "UI/Wordmark.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
using namespace Pine;
using namespace Pine::UI;

void FPassSession::Paint(APassTable& Table,UCanvas* Canvas)
{
    Zones.Reset();
    Pen D(Canvas,Table.PC,Zones,Ctrl.Pointer,Gold);
    D.Now=Time;D.DownId=PressedId;D.HotId=NavId>0?NavId:HoverId;D.HotAge=Time-HoverSince;
    if(!Prepared||Page==EViewPage::Error){
        D.Box(0,0,D.W,D.H,Dark);
        D.Banner(TEXT("布防数据不可用，请检查 Content/Design 后重启"),Coral,D.CY,650);
        return;
    }
    if(Test==26||Test==27||Test==29)return;
    if(Test==9){FallCaption(D);return;}
    auto& User=*Table.Records;
    ViewportMode=Table.GetWorld()&&Table.GetWorld()->GetGameViewport()&&Table.GetWorld()->GetGameViewport()->IsFullScreenViewport()?1:0;
    switch(Page){
    case EViewPage::Board:
        D.Zoomed=Zoom>1.005;
        Game.Hud(D,User.Floating);
        DrawRetryHint(D);
        if(D.Zoomed&&Game.End==Playing){
            D.Button({D.CX+572,107,204,48},106,FString::Printf(TEXT("%.1f 倍    F  全景"),Zoom),false,true,17);
        }
        break;
    case EViewPage::Title: Title(D,User);break;
    case EViewPage::Chapters: DrawChapters(D,Table);break;
    case EViewPage::Guide: Manual(D);break;
    case EViewPage::Settings: Preferences(D,User);break;
    case EViewPage::Break: Pause(D,User);break;
    case EViewPage::Confirm:
        if(BeforeQuestion==EViewPage::Chapters){
            DrawChapters(D,Table);
            Zones.Reset();
        }
        Confirm(D);break;
    case EViewPage::Report: Report(D,User);break;
    case EViewPage::Review: DrawFieldReview(D);break;
    default:break;
    }
    if(NavId>0&&Page!=EViewPage::Guide){
        for(const auto& Zone:Zones)if(Zone.Id==NavId){
            const Box2& Box=Zone.Bounds;
            for(double Sign:{-1.,1.}){
                P A(Box.Center().X+Sign*(Box.W*.5+5.),Box.Center().Y);
                D.Stroke(A-P(0,Box.H*.28),A+P(0,Box.H*.28),2.3,Gold);
                D.Dot(A,4.9,Gilt,4);
            }
            break;
        }
    }
    if(Test==13||(Test==14&&FrameNumber<381))CursorDemo(D);
    if(Time<SaveAlert)D.Banner(TEXT("未能读写本地进度    请检查存档文件"),Coral,D.H-168,568);
}

namespace
{
    void TitleRule(Pen& D,double X,double Y,double Radius){
        D.Wash({X-Radius,Y,Radius-11.,1.4},Alpha(Brass,0),Brass);
        D.Wash({X+11,Y,Radius-11.,1.4},Brass,Alpha(Brass,0));
        Knot(D,{X,Y},6,Gold);
    }
    void Caption(Pen& D,double X,double Y,const FString& Title,const FString& Detail){
        D.Text(Title,X,Y,36,Ivory);
        D.Text(Detail,X,Y+44,19,Gold,false);
    }
    void Seal(Pen& D,P O){
        D.Face({O.X-17,O.Y-34,34,68},C(0xED5832),C(0xA62520),C(0xFFBE75),4,1.55);
        D.Text(TEXT("守"),O.X,O.Y-14,21,Ivory);
        D.Text(TEXT("城"),O.X,O.Y+13,21,Ivory);
    }
}
void FPassSession::Title(Pen& D,const UPassProfile& Profile)
{
    const double X=D.CX-470,Y=D.CY-450;
    Skyline(D,X,Y,1.,Time);
    Summit(D,{X-4,Y+129},1.16,Time);
    const double Lift=8*exp(-PageAge*7.);
    P O(X-261.,Y+206+Lift);
    Wordmark(D,O+P(3.4,5.3),1.16,C(0x021418));
    Wordmark(D,O+P(.5,1.9),1.16,Brass);
    Wordmark(D,O,1.16,C(0xFFF0CA));
    Seal(D,{X+253,Y+264+Lift});
    D.Text(TEXT("B E A C O N S    O F    T H E    P A S S"),X,Y+353,16,Gold,false);
    for(double Sign:{-1.,1.}){
        const double U=X+Sign*173.;
        Knot(D,{U,Y+353},5,Gold);
        D.Stroke({U+Sign*10,Y+353},{U+Sign*45,Y+353},1.25,Brass);
    }

    // Fresh games open the atlas; a real checkpoint keeps its one-key resume.
    const Box2 Main{X-216,Y+414,432,82};
    const double Cy=Main.Center().Y+D.Control(Main,HasSave?112:Action::Campaign,true,true,Gold);
    Icon(D,HasSave?Glyph::Play:Glyph::Map,{X-173,Cy},16,Ink);
    D.Text(HasSave?TEXT("继续")+FString(Game.ChapterName())+TEXT("  ·  ")+OrderName(Saved.Round):FString(TEXT("选择关卡")),
        X-5,Cy,HasSave?24:28,Dark);
    Key(D,{X+174,Cy},TEXT("回车"),54,Gold);
    const Box2 Alt{X-216,Y+513,432,65};
    if(HasSave)IconButton(D,Alt,Action::Campaign,Glyph::Map,TEXT("选择关卡"),false,23);
    else{
        const double Y0=Alt.Center().Y+D.Control(Alt,112);
        Icon(D,Glyph::Play,{X-120,Y0},13,Gold);
        D.Text(TEXT("快速开始   ·   ")+FString(Game.ChapterName()),X+16,Y0,22,D.Over(112)?Gold:Ivory);
    }
    IconButton(D,{X-216,Y+595,208,62},101,Glyph::Book,TEXT("布防图鉴"),false,21);
    IconButton(D,{X+8,Y+595,208,62},Action::Settings,Glyph::Settings,TEXT("游戏设置"),false,21);
    TitleRule(D,X,Y+699,196);
    if(HasSave){
        Shield(D,{X-138,Y+744},14,C(0xF6AB79));
        D.Left(TEXT("城防 ")+N(Saved.Lives)+TEXT(" / ")+N(Game.MaxLives),X-116,Y+744,19,Ivory);
        D.Box(X,Y+732,1,24,Line);
        Coin(D,{X+44,Y+744},12);
        D.Left(TEXT("金币 ")+N(Saved.Coins),X+64,Y+744,19,Gold);
    }else if(Profile.WinsFor(Game.Chapter)>0){
        for(int I=0;I<3;I++)Star(D,{X-148+I*32.,Y+744},14,Profile.StarsFor(Game.Chapter)>I?Gold:Dim);
        D.Text(FString(Game.ChapterName())+TEXT("   最佳  ")+N(Profile.BestFor(Game.Chapter)),X+55,Y+744,19,Ivory);
    }else D.Text(TEXT("择地筑塔，守住五波来敌"),X,Y+744,20,Sub,false);
    const double R=D.W-28,B=D.H-79;
    Box2 Sound{R-429,B,62,52};
    double DY=D.Control(Sound,103);
    Icon(D,Profile.Muted?Glyph::Mute:Glyph::Sound,{Sound.Center().X,Sound.Center().Y+DY},15,Profile.Muted?Dim:Gold);
    D.Button({R-355,B,184,52},119,FString(TEXT("V   画质  ·  "))+PictureLabel(Profile.Picture),false,true,18);
    IconButton(D,{R-159,B,159,52},115,Glyph::Exit,TEXT("退出游戏"),false,18);
    if(D.Over(103)&&D.HotAge>.16){
        D.Panel({R-483,B-49,172,38},Shade,8);
        D.Text(Profile.Muted?TEXT("M   恢复声音"):TEXT("M   全部静音"),R-397,B-30,17,Ivory);
    }
}

void FPassSession::Pause(Pen& D,const UPassProfile& Profile)
{
    DimWorld(D);
    const double X=D.CX,Y=D.CY-318;
    Dialog(D,{X-353,Y,706,636});
    Caption(D,X,Y+65,AutoPause?TEXT("已自动暂停"):Game.Fighting?TEXT("战斗暂停"):TEXT("布防暂停"),
        FString(Game.ChapterName())+TEXT("    ·    ")+OrderName(Game.Round)+TEXT("    ·    ")+Game.Waves[Game.CurrentWave()].Title);
    TitleRule(D,X,Y+144,288);
    IconButton(D,{X-288,Y+169,576,70},110,Game.Hold?Glyph::Pause:Glyph::Play,
        Game.Hold?TEXT("返回战场   ·   战术暂停中"):TEXT("继续游戏"),true,25);
    IconButton(D,{X-288,Y+253,280,59},101,Glyph::Book,TEXT("布防图鉴"));
    IconButton(D,{X+8,Y+253,280,59},Action::Settings,Glyph::Settings,TEXT("游戏设置"));
    D.Button({X-288,Y+325,182,57},114,Game.Fighting?TEXT("重试本波"):TEXT("重新开局"));
    IconButton(D,{X-94,Y+325,188,57},Action::Campaign,Glyph::Map,TEXT("选择关卡"),false,19);
    D.Button({X+106,Y+325,182,57},111,TEXT("返回主菜单"));
    Rule(D,X-286,Y+406,572);
    ToggleButton(D,{X-288,Y+429,130,50},103,TEXT("声音"),!Profile.Muted);
    ToggleButton(D,{X-149,Y+429,130,50},104,TEXT("飘字"),Profile.Floating);
    ToggleButton(D,{X-10,Y+429,130,50},105,TEXT("震动"),Profile.Shake);
    D.Button({X+130,Y+429,158,50},119,FString(TEXT("V   画质 · "))+PictureLabel(Profile.Picture),false,true,17);
    D.Text(Game.Hold?TEXT("返回后仍可布防或施法，按空格继续战斗"):
        Game.Fighting?TEXT("离开后将从本波开战前的布阵继续"):TEXT("进度已保存，可随时回来继续布防"),X,Y+516,18,Sub,false);
    IconButton(D,{X-104,Y+551,208,47},115,Glyph::Exit,TEXT("退出游戏"),false,18);
}

void FPassSession::Preferences(Pen& D,const UPassProfile& Profile)
{
    DimWorld(D);
    const double X=D.CX-422,Y=D.CY-380;
    Dialog(D,{X,Y,844,760});
    D.Left(TEXT("游戏设置"),X+55,Y+66,34,Ivory);
    D.Button({X+642,Y+38,150,55},110,TEXT("Esc   返回"),true,true,19);
    Rule(D,X+54,Y+117,736);
    Heading(D,X+56,Y+158,TEXT("画面质量"));
    D.Left(TEXT("V  切换画质"),X+678,Y+158,17,Sub,false);
    const TCHAR* Desc[]={TEXT("降低显卡负担"),TEXT("按窗口尺寸渲染"),TEXT("超采样与精细阴影")};
    for(int I=0;I<3;I++){
        Box2 A{X+55+I*249.,Y+192,235,102};
        bool Chosen=I==Profile.Picture;
        double Offset=D.Control(A,Action::Quality+I,false,true,Gold,Chosen);
        D.Text(PictureLabel(I),A.Center().X,A.Y+32+Offset,25,Chosen?Gold:Ivory);
        D.Text(Desc[I],A.Center().X,A.Y+70+Offset,17,Sub,false);
        if(Chosen)Icon(D,Glyph::Mark,{A.X+A.W-25,A.Y+24+Offset},10,Gold);
    }
    Heading(D,X+56,Y+352,TEXT("显示模式"));
    D.Left(FString::Printf(TEXT("%d × %d"),D.Canvas->SizeX,D.Canvas->SizeY),X+225,Y+352,22,Ivory);
    D.Left(ViewportMode==1?TEXT("全屏"):TEXT("窗口"),X+410,Y+352,19,Mint);
    D.Button({X+528,Y+325,261,56},Action::Display,ViewportMode==1?TEXT("F11   切至窗口"):TEXT("F11   切至全屏"),false,true,19);
    Rule(D,X+54,Y+408,736);
    Heading(D,X+56,Y+447,TEXT("声音与战斗反馈"));
    D.Left(Profile.Muted?TEXT("已静音，按 M 恢复声音"):TEXT("拖动滑块或用左右键调节"),X+553,Y+447,17,Profile.Muted?Gold:Dim,false);
    const TCHAR* Names[]={TEXT("背景音乐"),TEXT("游戏音效"),TEXT("环境音效")};
    const Col Dyes[]={Gold,Mint,Blue};
    for(int I=0;I<3;++I){
        const int Id=Action::Volume+I;
        const double CY=Y+511+I*68.;
        const bool Active=D.Over(Id)||Slide==I;
        const int Level=Profile.Level(I);
        const Col Dye=Profile.Muted?Dim:Dyes[I];
        D.Left(Names[I],X+56,CY,19,Active?Dye:Ivory);
        const Box2 Area{X+152,CY-26,306,52};
        D.ZoneAt(Area,Id);
        if(Active)D.FillRect(Area,Alpha(Dye,.075f),9);
        const double Left=Area.X+16,Width=Area.W-32,Value=Width*Level*.01;
        D.Box(Left,CY-4,Width,8,C(0x385652),4);
        if(Level)D.Box(Left,CY-4,Value,8,Dye,FMath::Min(4.,Value*.5));
        for(int K=1;K<10;++K)D.Box(Left+Width*K*.1-1,CY-4,2,8,Alpha(Dark,.48f));
        const P Thumb(Left+Value,CY);
        D.Dot(Thumb,Active?13:11,Dark);
        D.Dot(Thumb,Active?10.5:8.5,Dye);
        D.Dot(Thumb,3.8,Active?Dark:Ivory,4);
        D.Text(N(Level)+TEXT("%"),X+498,CY,19,Dye);
    }
    ToggleButton(D,{X+553,Y+484,235,54},103,TEXT("M   全部声音"),!Profile.Muted);
    ToggleButton(D,{X+553,Y+552,235,54},104,TEXT("N   伤害飘字"),Profile.Floating);
    ToggleButton(D,{X+553,Y+620,235,54},105,TEXT("镜头震动"),Profile.Shake);
    D.Text(TEXT("更改后立即生效，自动保存到本机"),D.CX,Y+715,18,Sub,false);
}

void FPassSession::Confirm(Pen& D)
{
    DimWorld(D);
    double X=D.CX,Y=D.CY;
    Dialog(D,{X-366,Y-174,732,348});
    const bool New=Prompt==EPrompt::NewGame,Rewind=Prompt==EPrompt::Retry,Quit=Prompt==EPrompt::Exit;
    const bool Select=Prompt==EPrompt::Chapters;
    const bool InFight=Game.Fighting&&BeforeQuestion==EViewPage::Break;
    Col Hue=New||Quit?Coral:Gold;
    D.Dot({X,Y-123},22,Alpha(Hue,.14f),12);
    D.Text(TEXT("!"),X,Y-123,26,Hue);
    const FString Question=New?TEXT("重新开始「")+FString(Game.ChapterName())+TEXT("」？"):
        Rewind?TEXT("重试本波？"):Quit?TEXT("退出烽起关山？"):Select?TEXT("离开战斗，重新选关？"):TEXT("返回主菜单？");
    D.Text(Question,X,Y-62,32,Ivory);
    D.Text(New?TEXT("仅重置本关布阵。其他关卡和最高战绩会保留。"):Rewind?TEXT("恢复本波开战前的金币、城防和布阵，可全额拆塔。"):
        Quit&&!InFight?TEXT("已保存的布阵和战绩会保留在本机。"):TEXT("保留本波开战前的布阵，当前战斗进度会丢失。"),X,Y-3,20,Sub,false);
    D.Button({X-303,Y+55,293,64},110,TEXT("Esc   取消"),false,true,21);
    const double Rise=D.Control({X+10,Y+55,293,64},116,true,PageAge>.14,Hue);
    D.Text(New?TEXT("重新开局"):Rewind?TEXT("重试本波"):Quit?TEXT("确认退出"):Select?TEXT("选择关卡"):TEXT("返回主菜单"),X+156,Y+87+Rise,22,PageAge>.14?Dark:Dim);
}
