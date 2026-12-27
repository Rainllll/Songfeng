#pragma once
#include "Core/Types.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GlobalRenderResources.h"

namespace Pine
{
    inline const Col Paper=C(0xFFF7E4), Sub=C(0xCDDBD0), Dim=C(0x9BB3A7), Ink=C(0x0B2223);
    inline const Col Shade=Alpha(C(0x071F23),.91f), Line=Alpha(C(0xA6D3EA),.2f), Faint=Alpha(Paper,.12f);
    inline const Col Warm=C(0xFDD481), Coral=C(0xFFA18A), Mint=C(0x86EDD0);
    struct Pen
    {
        UCanvas* Canvas;
        APlayerController* PC;
        TArray<Zone>& Zones;
        P Mouse;
        Col Accent;
        double S,W,H,CX,CY;
        double Now=0,HotAge=0;
        int HotId=-1,DownId=-99;
        bool Zoomed=false;
        bool Over(int Id)const {return Id>0&&Id==HotId;}
        bool Down(int Id)const {return Over(Id)&&DownId==Id;}
        double HoverFade(int Id)const{return Over(Id)?FMath::Clamp(HotAge*9.,0.,1.):0.;}
        Pen(UCanvas* Screen,APlayerController* Controller,TArray<Zone>& Areas,P Cursor,Col Highlight)
          :Canvas(Screen),PC(Controller),Zones(Areas),Mouse(Cursor),Accent(Highlight)
        {
            S=FMath::Max(.01,FMath::Min(Screen->SizeX/1600.,Screen->SizeY/900.));
            W=Screen->SizeX/S;H=Screen->SizeY/S;CX=W*.5;CY=H*.5;
        }
        P Project(V Pos) const {
            P Q;
            if(!PC || !PC->ProjectWorldLocationToScreen(Pos,Q,true))return P(-5000,-5000);
            return Q/S;
        }
        void ZoneAt(Box2 Area,int Id){Zones.Add({Area,Id});}
        void RoundZone(P O,double R,int Id){Zones.Add({{O.X-R,O.Y-R,2.*R,2.*R},Id,true});}
        void Panel(Box2 Area,Col Fill=Shade,double Radius=16){
            Box(Area.X,Area.Y+3,Area.W,Area.H,Alpha(Ink,.17f),Radius);
            Box(Area.X,Area.Y,Area.W,Area.H,Fill,Radius);
        }
        void FillRect(Box2 Area,Col Tint,double Radius=0){Box(Area.X,Area.Y,Area.W,Area.H,Tint,Radius);}
        // Vertical washes use vertex colours in the same antialiased mesh as the edge.
        void Polygon(const TArray<P>& Points, Col Fill,const P* FanOrigin=nullptr,const Col* Bottom=nullptr)
        {
            // UE draws this layer after temporal AA. Feather the silhouette by one
            // physical pixel so small health bars and slanted icon edges stay clean.
            TArray<P,TInlineAllocator<48>> Rim;
            Rim.Reserve(Points.Num());
            for(const P& Pixel:Points){
                P Q=Pixel*S;
                if(Rim.IsEmpty()||(Q-Rim.Last()).SizeSquared()>.0001)Rim.Add(Q);
            }
            if(Rim.Num()>1&&(Rim.Last()-Rim[0]).SizeSquared()<.0001)Rim.Pop();
            const int Count=Rim.Num();
            if(Count<3)return;
            double SignedArea=0;
            for(int i=0;i<Count;i++){
                const P& A=Rim[i];const P& B=Rim[(i+1)%Count];
                SignedArea+=A.X*B.Y-A.Y*B.X;
            }
            const double Sign=SignedArea>0.?1.:-1.;
            auto Outward=[&](int i){
                P Edge=Rim[(i+1)%Count]-Rim[i];
                return P(Edge.Y,-Edge.X).GetSafeNormal()*Sign;
            };
            TArray<P,TInlineAllocator<48>> Inside,Outside;
            Inside.Reserve(Count);Outside.Reserve(Count);
            P Prev=Outward(Count-1);
            for(int i=0;i<Count;i++){
                const P Next=Outward(i);
                const P Delta=(Prev+Next)*(.55/FMath::Max(.76,1.+(Prev|Next)));
                Inside.Add(Rim[i]-Delta*.8);
                Outside.Add(Rim[i]+Delta*1.09);
                Prev=Next;
            }
            TArray<FCanvasUVTri> Tris;
            Tris.Reserve(Count*3);
            auto Triangle=[&](P A,P B,P D,Col CA,Col CB,Col CD){
                FCanvasUVTri& Face=Tris.AddDefaulted_GetRef();
                Face.V0_Pos=A;Face.V1_Pos=B;Face.V2_Pos=D;
                Face.V0_UV=Face.V1_UV=Face.V2_UV=P(0,0);
                Face.V0_Color=CA;Face.V1_Color=CB;Face.V2_Color=CD;
            };
            const Col Clear=Alpha(Fill,0.f);
            if(Bottom){
                double MinY=Rim[0].Y,MaxY=MinY;
                for(P Q:Rim){MinY=FMath::Min(MinY,Q.Y);MaxY=FMath::Max(MaxY,Q.Y);}
                const double Mult=1./FMath::Max(.001,MaxY-MinY);
                auto Dye=[&](P Q){return Mix(Fill,*Bottom,(Q.Y-MinY)*Mult);};
                for(int i=2;i<Count;i++)Triangle(Inside[0],Inside[i-1],Inside[i],Dye(Inside[0]),Dye(Inside[i-1]),Dye(Inside[i]));
                for(int i=0;i<Count;i++){
                    int k=(i+1)%Count;Col A=Dye(Inside[i]),B=Dye(Inside[k]);
                    Triangle(Inside[i],Outside[i],Outside[k],A,Alpha(A,0.f),Alpha(B,0.f));
                    Triangle(Inside[i],Outside[k],Inside[k],A,Alpha(B,0.f),B);
                }
            }else{
            // Concave emblems with a shared interior point use a single continuous
            // fan. Only their outer edges need partial pixel coverage.
            if(FanOrigin){
                const P Anchor=*FanOrigin*S;
                for(int i=0;i<Count;i++)Triangle(Anchor,Inside[i],Inside[(i+1)%Count],Fill,Fill,Fill);
            }else{
                for(int i=2;i<Count;i++)Triangle(Inside[0],Inside[i-1],Inside[i],Fill,Fill,Fill);
            }
            for(int i=0;i<Count;i++){
                int k=(i+1)%Count;
                Triangle(Inside[i],Outside[i],Outside[k],Fill,Clear,Clear);
                Triangle(Inside[i],Outside[k],Inside[k],Fill,Clear,Fill);
            }
            }
            FCanvasTriangleItem Item(Tris,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Item);
        }
        void Cut(Box2 A,double Chamfer,Col Top,Col Bottom)
        {
            double X=A.X,Y=A.Y,R=X+A.W,B=Y+A.H;
            double K=FMath::Min(Chamfer,.5*FMath::Min(A.W,A.H));
            if(K<0||A.W<1||A.H<1)return;
            Polygon({{X+K,Y},{R-K,Y},{R,Y+K},{R,B-K},{R-K,B},{X+K,B},{X,B-K},{X,Y+K}},Top,nullptr,&Bottom);
        }
        static Box2 Inset(Box2 A,double D){
            return {A.X+D,A.Y+D,A.W-2.*D,A.H-2.*D};
        }
        void Face(Box2 A,Col Top,Col Bottom,Col Trim,double Corner=8,double Border=1.45)
        {
            Cut(A,Corner,Trim,Mix(Trim,Ink,.33f));
            Cut(Inset(A,Border),Corner*.87,Top,Bottom);
        }
        void Wash(Box2 A,Col LeftEdge,Col RightEdge){
            Gradient(A,LeftEdge,RightEdge,RightEdge,LeftEdge);
        }
        void Gradient(Box2 A,Col TL,Col TR,Col BR,Col BL)
        {
            P Q(A.X*S,A.Y*S),R((A.X+A.W)*S,(A.Y+A.H)*S);
            FCanvasUVTri U,V0;
            U.V0_Pos=Q;U.V1_Pos=P(R.X,Q.Y);U.V2_Pos=R;
            V0.V0_Pos=Q;V0.V1_Pos=R;V0.V2_Pos=P(Q.X,R.Y);
            U.V0_UV=U.V1_UV=U.V2_UV=V0.V0_UV=V0.V1_UV=V0.V2_UV=P(0,0);
            U.V0_Color=V0.V0_Color=TL;U.V1_Color=TR;
            U.V2_Color=V0.V1_Color=BR;V0.V2_Color=BL;
            TArray<FCanvasUVTri> Triangles={U,V0};
            FCanvasTriangleItem Item(Triangles,GWhiteTexture);Item.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Item);
        }
        void Box(double X,double Y,double Width,double Height,Col Fill,double Radius=0)
        {
            if(Width<=0||Height<=0)return;
            if(Radius<=0||FMath::Min(Width,Height)*S<=1.5){
                FCanvasTileItem Rect(P(X*S,Y*S),P(Width*S,Height*S),Fill);
                Rect.BlendMode=SE_BLEND_Translucent;
                Canvas->DrawItem(Rect);
                return;
            }
            double R=FMath::Min(Radius,FMath::Min(Width,Height)*.5);
            P Center[4]={{X+Width-R,Y+R},{X+Width-R,Y+Height-R},{X+R,Y+Height-R},{X+R,Y+R}};
            TArray<P> Q;
            for(int k=0;k<4;k++) for(int j=0;j<=6;j++)
            {
                double A=(k-1+j/6.)*UE_DOUBLE_HALF_PI;
                Q.Add(Center[k]+P(cos(A),sin(A))*R);
            }
            Polygon(Q,Fill);
        }
        void Text(FString Value,double X,double Y,int Size,Col Tint,bool Bold=true,bool Center=true)
        {
            FSlateFontInfo Font(GEngine->GetMediumFont(),FMath::Max(7,FMath::RoundToInt(Size*S*.75)),Bold?TEXT("Bold"):TEXT("Regular"));
            FCanvasTextItem T(P(FMath::RoundToDouble(X*S),FMath::RoundToDouble(Y*S)),FText::FromString(Value),Font,Tint);
            T.bCentreX=Center;T.bCentreY=true;
            T.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(T);
        }
        void Stroke(P A,P B,double Weight,Col Tint)
        {
            P T=(B-A).GetSafeNormal(),R=P(T.Y,-T.X)*Weight*.5;
            Polygon({A+R,B+R,B-R,A-R},Tint);
        }
        void Ring(P Center,double Radius,double Width,Col Tint)
        {
            for(int i=0;i<32;i++){
                double t=UE_DOUBLE_PI*i/16.,s=UE_DOUBLE_PI*(i+1)/16.;
                Stroke(Center+P(cos(t),sin(t))*Radius, Center+P(cos(s),sin(s))*Radius,Width,Tint);
            }
        }
        void Shard(P O,double Size,Col Top,Col Bottom)
        {
            P A=O-P(0,Size),B=O+P(Size*.65,-Size*.1),C=O+P(0,Size),D=O-P(Size*.65,Size*.1);
            Polygon({A,B,O,D},Top); Polygon({O,B,C,D},Bottom);
            Polygon({A,O,D},Alpha(Pine::C(0xFFFFFF),.39f));
            Polygon({O,D,C},Alpha(Pine::C(0xFFFFFF),.18f));
        }

        void Left(const FString& Value,double X,double Y,int Size,Col Tint=Paper,bool Bold=true){
            Text(Value,X,Y,Size,Tint,Bold,false);
        }
        void Dot(P Center,double Radius,Col Tint,int Sides=24){
            TArray<P> Points;
            for(int i=0;i<Sides;i++)Points.Add(Center+Ray(Tau*i/Sides)*Radius);
            Polygon(Points,Tint);
        }
        void Progress(Box2 Area,double Ratio,Col Tint,Col Behind=Faint)
        {
            FillRect(Area,Behind,Area.H*.5);
            Area.W*=FMath::Clamp(Ratio,0.,1.);
            if(Area.W>.5)FillRect(Area,Tint,Area.H*.5);
        }
        double Control(Box2 Area,int Id,bool Primary=false,bool Enabled=true,Col Dye=Warm,bool Chosen=false){
            const bool Hot=Enabled&&Over(Id);
            double Fall=Down(Id)?2.:0.;
            double Lift=Hot&&!Down(Id)?HoverFade(Id):0.;
            double Offset=Fall-Lift;
            double Radius=FMath::Min(11.,Area.H*.18);
            Col Top=Primary?Mix(Dye,Paper,.4f):Chosen?C(0x235750):C(0x214644);
            Col Base=Primary?Mix(Dye,C(0xA25316),.32f):Chosen?C(0x133A39):C(0x122E31);
            Col Trim=Primary?C(0xFFE5AB):Chosen?Dye:C(0x55716A);
            if(!Enabled){Top=C(0x223636);Base=C(0x14292C);Trim=C(0x38504D);}
            else if(Hot){
                Top=Mix(Top,Primary?Paper:Dye,Primary?.4f:.09f);
                Base=Mix(Base,Dye,.065f);Trim=Primary?Paper:Dye;
            }
            if(Fall>0.){Top=Mix(Top,Ink,.22f);Base=Mix(Base,Ink,.19f);}
            if(Enabled)Cut({Area.X,Area.Y+3,Area.W,Area.H},Radius,Alpha(Ink,.36f),Primary?C(0x854524):Alpha(C(0x041617),.86f));
            Area.Y+=Offset;
            Face(Area,Top,Base,Trim,Radius,Hot||Chosen?2.:1.3);
            if(Primary&&Enabled){
                Box(Area.X+Radius,Area.Y+2.5,Area.W-2*Radius,1.25,Alpha(Paper,.45f));
                Box(Area.X+Radius,Area.Y+Area.H-3.5,Area.W-2*Radius,1.2,Alpha(C(0xA35B2B),.52f));
            }
            Area.Y-=Offset;ZoneAt(Area,Enabled?Id:0);
            return Offset;
        }
        void Button(Box2 Area,int Id,const FString& Caption,bool Primary=false,bool Enabled=true,int Size=19){
            const double Shift=Control(Area,Id,Primary,Enabled,Accent);
            Text(Caption,Area.Center().X,Area.Center().Y+Shift,Size,!Enabled?Dim:Primary?Ink:Over(Id)?Warm:Paper);
        }
        void Tag(P Where,const FString& Caption,Col Tint,double Width=85,int Size=16){
            Box(Where.X-Width*.5,Where.Y-15,Width,30,Alpha(Tint,.14f),8);
            Text(Caption,Where.X,Where.Y,Size,Tint);
        }
        void Banner(const FString& Msg,Col Tint,double Ypos,double Width=410){
            double L=CX-Width*.5;
            Cut({L,Ypos-21,Width,42},13,Alpha(C(0x0A2727),.98f),Alpha(C(0x071C20),.97f));
            Dot({L+17,Ypos},4.5,Tint,4);Dot({L+Width-17,Ypos},4.5,Tint,4);
            Text(Msg,CX,Ypos,19,Tint);
        }
    };
}
