#include "Core/Session.h"
#include "UI/Wordmark.h"
#include "Engine/Texture2D.h"

using namespace Pine;
using namespace Pine::UI;

namespace
{
    // The ridge behind the autumn pass fades into the winter ridge at centre.
    void Mountains(Pen& D)
    {
        const double X=D.CX,Y=D.CY-450;
        D.Gradient({0,0,D.W,D.H},C(0x102F2C),C(0x0B2733),C(0x081B24),C(0x041C1C));
        D.Gradient({0,Y,D.W,504},Alpha(Gold,0),Alpha(Blue,0),Alpha(Blue,.21f),Alpha(Gold,.26f));
        for(int K=0;K<3;++K){
            const Col Left[]={C(0x41645A),C(0x224A43),C(0x14332F)};
            const Col Right[]={C(0x38576A),C(0x1C4051),C(0x102D38)};
            auto Ridge=[&](double U){
                const double H=Y+158.+K*96.+72.*sin(U*.009+1.6*K)+24.*cos(U*.022+6.*K)+9.*sin(U*.056+K);
                return P(U,H+FMath::Max(0.,.9-FMath::Abs(U-X)/760.)*259.);
            };
            P A=Ridge(0);
            for(double U=28;U<D.W+28;U+=28){
                P B=Ridge(U);
                const Col Edge=Mix(Left[K],Right[K],U/D.W);
                const Col Base=Mix(Edge,Dark,.92f);
                D.Polygon({A,B,{B.X,D.H},{A.X,D.H}},Edge,nullptr,&Base);
                if(K==0)D.Stroke(A,B,1.5,Alpha(U<X?Gold:Blue,.23f));
                if(K==2&&FMath::Abs(U-X)>646.)PineSprig(D,A+P(0,21),.49+.2*cos(U),.12*sin(U),Edge);
                A=B;
            }
        }
        for(double Sign:{-1.,1.}){
            const double Side=Sign<0?0.:D.W;
            for(int K=0;K<2;K++){
                const Col Shade0=K?C(0x04191B):C(0x0C2929);
                const double Floor=D.H-K*18.;
                P A(Side,Floor-206.+K*82.);
                for(int I=1;I<=22;I++){
                    P B(Side-Sign*I*37.,Floor-211.+I*13.+K*82.+sin(I*.56+K+Sign)*32.);
                    if(A.Y<D.H&&B.Y<D.H)
                        D.Polygon({A,B,{B.X,D.H},{A.X,D.H}},Shade0);
                    if(I<10-K*3)PineSprig(D,A+P(0,5),1.72-.14*I+.31*sin(I),-.12*Sign,Shade0);
                    A=B;
                }
            }
            for(int I=0;I<4;++I){
                const double U=X+Sign*(322.+I*28.+sin(.53*D.Now+I)*7.);
                const double V=Y+74.+sin(I+Sign)*15.+I*6.;
                const double Wing=5.+2.1*cos(D.Now*1.95+I);
                D.Stroke({U-8,V-Wing},{U,V},1.7,Alpha(Gilt,.73f));
                D.Stroke({U,V},{U+7,V-Wing*.7},1.6,Alpha(Gilt,.73f));
            }
        }
        for(int I=0;I<68;I++){
            const double U=FMath::Fmod(1421.*I+22.+15.*sin(D.Now*.63+I*3.1),D.W);
            const double V=FMath::Fmod(I*237.+(8.+I%11)*D.Now,D.H);
            if(FMath::Abs(U-X)<250.&&(V<Y+165.||V>Y+668.))continue;
            D.Dot({U,V},1.1+I%3*.56,Alpha(U<X?Gold:Blue,.26f+.19f*sin(I+D.Now)),4);
        }
    }

    void Illustration(Pen& D,Box2 Frame,UTexture2D* Image,bool Snow,bool Focus,double Age)
    {
        const Col Hue=Snow?Blue:Gold;
        if(Image&&Image->GetResource()&&Image->GetSizeX()>1){
            // The UV inset animates inside the fixed frame and never covers a
            // control. Both source images are native 2048 x 1024 game captures.
            const double Pad=Focus?.006+.006*sin(Age*.76):0.;
            D.Canvas->K2_DrawTexture(Image,P(Frame.X,Frame.Y)*D.S,P(Frame.W,Frame.H)*D.S,
                {Pad,Pad},{1.-2.*Pad,1.-2.*Pad},FLinearColor::White,BLEND_Opaque);
        }else{
            D.Gradient(Frame,Dark,Ink,Paint,Dark);
            Summit(D,Frame.Center(),1.22,D.Now);
        }
        if(!Focus)D.FillRect(Frame,Alpha(Dark,.15f));
        const Col Edge=Alpha(C(0x041719),.58f),Clear=Alpha(Dark,0);
        D.Gradient({Frame.X,Frame.Y,Frame.W,63},Edge,Edge,Clear,Clear);
        D.Gradient({Frame.X,Frame.Y+Frame.H-49,Frame.W,49},Clear,Clear,Edge,Edge);
        if(Focus)for(int J=0;J<(Snow?32:14);J++){
            double V=FMath::Fmod(31.+J*129.+D.Now*(19+J%13),Frame.H-12.);
            double U=22.+FMath::Fmod(18.+J*157.,Frame.W-44.)+12.*sin(1.27*D.Now+J);
            P Q(Frame.X+U,Frame.Y+V+6);
            float A=FMath::Clamp(FMath::Min(V,Frame.H-12.-V)*.035,0.,.76);
            if(Snow)D.Dot(Q,1.45+J%3*.54,Alpha(Paper,A),8);
            else{
                P B=Ray(D.Now*1.77+J)*(3.6+J%3),Tip(-B.Y*.41,B.X*.41);
                D.Polygon({Q-B,Q+Tip,Q+B,Q-Tip},Alpha(J%2?Gold:Coral,A));
            }
        }
        D.Box(Frame.X,Frame.Y+Frame.H-1.5,Frame.W,1.5,Alpha(Hue,Focus?.85f:.44f));
    }
}

void FPassSession::DrawChapters(Pen& D,const APassTable& Table)const
{
    const auto& Profile=*Table.Records;
    const double X=D.CX,Y=D.CY-450.;
    Mountains(D);
    const bool Live=Page==EViewPage::Chapters;
    const double FadeIn=Live?exp(-PageAge*9.):0.;
    Wordmark(D,{X-69.,Y+26.},.33,Gilt);
    D.Text(TEXT("选择关卡"),X,Y+100.,46,Ivory);
    for(double Side:{-1.,1.}){
        const double U=X+Side*133.;
        Knot(D,{U,Y+101},8,Gold);
        D.Stroke({U+Side*14,Y+101},{U+Side*112,Y+101},1.4,Brass);
        D.Stroke({U+Side*20,Y+106},{U+Side*63,Y+106},1.1,Alpha(Gold,.52f));
    }
    int Stars=0;
    for(int I=0;I<ChapterCount;++I)Stars+=Profile.StarsFor(I);
    Star(D,{X+530,Y+90},17,Gold);
    D.Left(TEXT("星数   ")+N(Stars)+TEXT(" / ")+N(ChapterCount*3),X+561,Y+90,22,Ivory);
    const double Shift=D.Control({X-666,Y+61,180,56},110);
    Key(D,{X-627,Y+89+Shift},TEXT("Esc"),46,Gold);
    D.Text(TEXT("主菜单"),X-548,Y+89+Shift,20,D.Over(110)?Gold:Ivory);

    constexpr double Width=644.,Gap=42.,Height=517.;
    for(int I=0;I<ChapterCount;++I){
        const auto& Data=Atlas[I];
        const auto& Info=Status[I];
        const int Id=Action::Chapter+I;
        const bool Snow=Data.Twin(),Active=Game.Chapter==I,Hot=Live&&D.Over(Id);
        const bool Resume=Info.Round>=0;
        const int Wins=Profile.WinsFor(I);
        const Col Hue=Snow?Blue:Gold;
        const double L=X+(I-(ChapterCount-1)*.5)*(Width+Gap)-Width*.5;
        const double Top=Y+163;
        const double V=Top+17.*FadeIn+(D.Down(Id)&&Live?2.:Hot?-3.*D.HoverFade(Id):0.);
        const Box2 Frame{L,V,Width,Height};
        D.ZoneAt({L,Top,Width,Height},Id);
        D.Cut({L,V+8,Width,Height+2},17,Alpha(Dark,.7f),Alpha(C(0x000F12),.69f));
        const Col Trim=Active?Gold:Hot?Hue:Snow?C(0x557B84):C(0x8D7957);
        if(Active)D.Cut(Pen::Inset(Frame,-5),20,Alpha(Gold,.20f),Alpha(Brass,.14f));
        D.Face(Frame,Snow?C(0x133444):C(0x21413A),Snow?C(0x0A242C):C(0x0B2525),
            Trim,16,Active?3.:Hot?2.:1.5);
        Illustration(D,{L+12,V+12,620,310},Table.Landscapes[I].Get(),Snow,Active,Time);
        for(double Side:{-1.,1.}){
            const double U=L+Width*.5+(Width*.5-7.)*Side;
            D.Stroke({U-Side*10,V+7},{U,V+17},2,Trim);
            D.Stroke({U-Side*10,V+Height-7},{U,V+Height-17},2,Trim);
        }
        D.Face({L+28,V+29,106,40},Alpha(Dark,.93f),Alpha(Ink,.96f),Hue,7,1.5);
        D.Text(I==0?TEXT("第一关"):TEXT("第二关"),L+81,V+49,20,Hue);
        if(Active){
            const P Pin(L+Width-53,V+49);
            D.Dot(Pin,23,Dark,8);
            D.Dot(Pin,20,Gold,8);
            Icon(D,Glyph::Mark,Pin,12,Dark);
            Knot(D,{L+Width*.5,V+Height},9,Gold);
        }
        D.Left(Data.ChapterName(),L+34,V+362,37,Ivory);
        D.Box(L+164,V+349,1.4,26,Alpha(Hue,.6f));
        D.Left(Snow?TEXT("雪谷双桥"):TEXT("秋林山道"),L+187,V+363,21,Hue);
        for(int K=0;K<3;++K){
            const P O(L+503.+K*42.,V+362);
            const bool Earned=K<Profile.StarsFor(I);
            Star(D,O,18,Earned?Gold:Mix(Hue,Dim,.8f));
            if(!Earned)Star(D,O,13,Snow?C(0x102E36):C(0x102F2A));
        }
        int Total=0;
        for(const auto& Wave:Data.Waves)Total+=Wave.Arrivals[0]+Wave.Arrivals[1];
        const FString Stats=N(Data.Waves.Num())+TEXT(" 波   ·   ")+N(Total)+TEXT(" 名敌军");
        D.Left(Stats,L+36,V+411,19,Sub,false);
        if(Wins>0){
            D.Left(TEXT("通关 ")+N(Wins)+TEXT(" 次"),L+343,V+411,18,Sub,false);
            D.Left(TEXT("最高 ")+N(Profile.BestFor(I)),L+475,V+411,18,Gold);
        }else D.Left(TEXT("尚未通关"),L+508,V+411,18,Sub,false);
        Rule(D,L+32,V+442,Width-64);
        const double Row=V+476;
        D.Left(Resume?TEXT("进度   ")+OrderName(Info.Round):FString(TEXT("初始资源")),L+36,Row,20,Resume?Mint:Ivory);
        Shield(D,{L+255,Row},13,Coral);
        D.Left(TEXT("城防  ")+N(Resume?Info.Lives:Data.MaxLives)+TEXT(" / ")+N(Data.MaxLives),L+278,Row,19,Paper);
        Coin(D,{L+483,Row},12);
        D.Left(TEXT("金币  ")+N(Resume?Info.Coins:Data.Budget),L+506,Row,19,Gold);
    }

    const double Row=Y+723;
    const double StartX=X-(HasSave?342.:229.);
    const Box2 Start{StartX,Row,458,76};
    const double CY=Start.Center().Y+D.Control(Start,112,true,true,Gold);
    const FString Label=HasSave?TEXT("继续")+FString(Game.ChapterName())+TEXT("  ·  ")+OrderName(Saved.Round):
        (Profile.WinsFor(Game.Chapter)>0?TEXT("再战"):TEXT("进入"))+FString(Game.ChapterName());
    Icon(D,Glyph::Play,{StartX+40,CY},14,Dark);
    D.Text(Label,Start.Center().X-7,CY,HasSave?24:27,Dark);
    Key(D,{StartX+413,CY},TEXT("回车"),55,Gold);
    if(HasSave)IconButton(D,{X+134,Row,208,76},113,Glyph::Redo,TEXT("重新开局"),false,21);
    D.Text(TEXT("左右方向键或 1 / 2 选关      ·      H 查看图鉴      ·      各关独立保存"),X,Y+848,18,Sub,false);
}
