#pragma once
#include "UI/Panels.h"

namespace Pine::UI
{
    // Positions are logical pixels. Only the buttons capture input, never the
    // circular decoration, the tooltip, or the gaps between neighbouring icons.
    struct WheelSlot {
        int Id;
        P Center;
        double Hit;
    };

    struct WheelLayout
    {
        P Center;
        double Radius;
        TArray<WheelSlot,TInlineAllocator<8>> Slots;
        Box2 Window,OwnTag;
        TArray<Box2,TInlineAllocator<4>> Reserved;
        TArray<Box2,TInlineAllocator<SiteCount>> Models;
        int Site;

        static double Distance(P Point,const Box2& Box){
            return P(FMath::Max(0.,FMath::Abs(Point.X-Box.Center().X)-Box.W*.5),
                     FMath::Max(0.,FMath::Abs(Point.Y-Box.Center().Y)-Box.H*.5)).Size();
        }
        static double Overlap(const Box2& A,const Box2& B){
            return FMath::Max(0.,FMath::Min(A.X+A.W,B.X+B.W)-FMath::Max(A.X,B.X))*
                   FMath::Max(0.,FMath::Min(A.Y+A.H,B.Y+B.H)-FMath::Max(A.Y,B.Y));
        }

        WheelLayout(Pen& D,const Pass& B):Site(B.Selected)
        {
            Window={7,97,D.W-14,D.H-220};
            if(!B.Fighting)Reserved.Add({D.CX-784,D.H-171,248,50});
            if(B.Boss())Reserved.Add({D.CX-396,96,528,56});
            if(D.Zoomed)Reserved.Add({D.CX+568,101,214,60});
            for(int I=0;I<B.Sites.Num();++I){
                const auto& A=B.Towers[I];
                const P Foot=D.Project(At(B.Sites[I],23));
                const double Base=(D.Project(At(B.Sites[I]+P(98,0),23))-Foot).Size();
                const double Head=A.Kind<0?Base*.64:
                    Foot.Y-D.Project(At(B.Sites[I],TowerHeight(A.Kind))).Y+Base*.25;
                const double Width=Base*(A.Kind<0?.77:.86);
                const double Low=A.Kind<0?Base*.62:FMath::Max(40.,Base*.72);
                Models.Add({Foot.X-Width,Foot.Y-Head,Width*2.,Head+Low});
                if(I!=Site)continue;
                Center=Foot-P(0,Base*.62);
                Center.X=FMath::Clamp(Center.X,Window.X,Window.X+Window.W);
                Center.Y=FMath::Clamp(Center.Y,Window.Y,Window.Y+Window.H);
                Radius=FMath::Clamp(Base+44.,88.,171.);
                OwnTag={Foot.X-24,Foot.Y+6,48,28};
            }
            const int Level=B.Towers[Site].Rank;
            if(FitEdge(Level))return;
            Tracks.Add({Radius,0.,360.});
            // Keep the six utility buttons in their familiar locations. The
            // top arrow opens into two specialisations with a gap in between.
            Place(Action::Sell,-106);
            Place(Action::Close,-64);
            Place(Action::Target+First,64);
            Place(Action::Target+Heavy,106);
            Place(Action::Target+Swift,148);
            Place(Action::Target+Cluster,-148);
            if(Level==2){
                Place(Action::SpecialA,-21);
                Place(Action::SpecialB,21);
            }else Place(Level==1?Action::Raise:Action::Mastery,0);
        }

        struct Arc { double R,Start,Sweep; };
        TArray<Arc,TInlineAllocator<2>> Tracks;
        static double TouchRadius(int Id){return Id==Action::Raise?25.:Id==Action::Close?20.:22.;}
        P OnCircle(double R,double Degrees)const{return Center+Ray((Degrees-90.)*Tau/360.)*R;}
        bool Allowed(P Q,double Hit)const
        {
            if(Q.X<Window.X+Hit||Q.X>Window.X+Window.W-Hit||
               Q.Y<Window.Y+Hit||Q.Y>Window.Y+Window.H-Hit)return false;
            for(const auto& Box:Reserved)if(Distance(Q,Box)<Hit+2.)return false;
            return Distance(Q,OwnTag)>=Hit+2.;
        }

        // Find the longest visible arc, including arcs crossing twelve o'clock.
        Arc FreeArc(double R)const
        {
            constexpr int N=120;
            bool Open[N];
            for(int I=0;I<N;I++)Open[I]=Allowed(OnCircle(R,I*3.),26.);
            int Longest=0,From=0,Run=0;
            for(int I=0;I<2*N;I++){
                Run=Open[I%N]?Run+1:0;
                if(Run>Longest){Longest=Run;From=I-Run+1;}
                if(Longest==N)break;
            }
            return {R,From*3.,FMath::Max(0,Longest-1)*3.};
        }
        bool Row(Arc Track,const int* Ids,int Count)
        {
            const double Delta=Track.Sweep/(Count-1);
            if(2.*Track.R*sin(Delta*Tau/720.)<50.)return false;
            for(int I=0;I<Count;I++){
                const P Q=OnCircle(Track.R,Track.Start+I*Delta);
                const double Hit=TouchRadius(Ids[I]);
                if(Penalty(Q,Hit)>=400.)return false;
                Slots.Add({Ids[I],Q,Hit});
            }
            Tracks.Add(Track);return true;
        }
        bool FitEdge(int Level)
        {
            const bool Split=Level==2;
            const int Top=Level==1?Action::Raise:Level==2?Action::SpecialA:Action::Mastery;
            constexpr int FirstId=Action::Target;
            const int Sequence[]={FirstId,FirstId+1,FirstId+2,FirstId+3,Action::Sell,Action::Close,Top,Action::SpecialB};
            const double Angles[]={64.,106.,148.,212.,254.,296.,Split?339.:360.,381.};
            const int Count=Split?8:7;
            bool Edge=false;
            for(int I=0;I<Count;I++)if(!Allowed(OnCircle(Radius,Angles[I]),TouchRadius(Sequence[I]))){Edge=true;break;}
            if(!Edge)return false;

            // Distribute the same clockwise order on the visible part of the wheel.
            for(double Extra:{0.,8.,16.,28.}){
                const Arc Track=FreeArc(Radius+Extra);
                if(Track.Sweep<100.)continue;
                int Start=0;double Best=1.e20;
                for(int Offset=0;Offset<Count;Offset++){
                    double Cost=0.;
                    for(int I=0;I<Count;I++){
                        const double Gap=Angles[(I+Offset)%Count]-(Track.Start+Track.Sweep*I/(Count-1));
                        Cost+=1.-cos(Gap*Tau/360.);
                    }
                    if(Cost<Best){Start=Offset;Best=Cost;}
                }
                int Ordered[8];
                for(int I=0;I<Count;I++)Ordered[I]=Sequence[(Start+I)%Count];
                if(Row(Track,Ordered,Count))return true;
                Slots.Reset();
            }
            // At a zoomed-in corner there may be less than half a circle. Keep
            // target priorities together on the inside and tower actions outside.
            for(double Extra:{0.,12.,24.}){
                const Arc Inner=FreeArc(Radius+Extra);
                const Arc Outer=FreeArc(Inner.R+54.);
                const int Actions[]={Action::Close,Top,Split?Action::SpecialB:Action::Sell,Action::Sell};
                if(Row(Inner,Sequence,4)&&Row(Outer,Actions,Split?4:3))return true;
                Slots.Reset();Tracks.Reset();
            }
            return false;
        }
        void DrawTracks(Pen& D)const
        {
            for(const auto& Track:Tracks){
                const int Parts=FMath::Max(4,FMath::CeilToInt(Track.Sweep/6.));
                P From=OnCircle(Track.R,Track.Start);
                for(int J=1;J<=Parts;J++){
                    const P To=OnCircle(Track.R,Track.Start+Track.Sweep*J/Parts);
                    D.Stroke(From,To,3.2,Alpha(Dark,.54f));
                    D.Stroke(From,To,1.35,Alpha(Gilt,.83f));
                    From=To;
                }
            }
        }

        double Penalty(P Q,double Hit)const
        {
            if(!Allowed(Q,Hit))return 1.e9;
            for(const auto& Icon:Slots)
                if((Q-Icon.Center).SizeSquared()<FMath::Square(Hit+Icon.Hit+4.))return 1.e9;
            double Cost=0;
            for(int I=0;I<Models.Num();++I){
                if(I==Site)continue;
                const double D=Distance(Q,Models[I]);
                if(D<Hit)Cost+=4.*(Hit-D);
                if(D<4.)Cost+=400.;
            }
            return Cost;
        }
        void Place(int Id,double Angle)
        {
            const double Hit=TouchRadius(Id);
            double Best=1.e8;
            P Choice=Center;
            // Start on the circle. At an edge, fold the unavailable arc toward
            // free space without shrinking the hit areas or moving the camera.
            for(double Lift:{0.,-6.,7.,17.,30.,48.,62.,87.,114.,146.,180.}){
                const double Stretch=FMath::Abs(Lift)*2.2;
                if(Stretch>=Best)continue;
                for(int J=0;J<120;++J){
                    const double Turn=((J+1)/2)*3.;
                    const double Drift=Stretch+Turn;
                    if(Drift>=Best)break;
                    const P Q=OnCircle(Radius+Lift,Angle+(J%2?Turn:-Turn));
                    const double Score=Drift+Penalty(Q,Hit);
                    if(Score<Best){Choice=Q;Best=Score;}
                }
                if(Best==0.)break;
            }
            Slots.Add({Id,Choice,Hit});
        }

        // Try both sides of the hovered icon, then slide along that side to
        // clear the rest of the wheel, the tower silhouettes and fixed HUD.
        Box2 ToolBox(const WheelSlot& Item,double Width,double Height)const
        {
            Box2 Choice{};
            double Best=1.e20;
            auto Try=[&](double X,double Y){
                Box2 A{FMath::Clamp(X,Window.X,Window.X+Window.W-Width),
                       FMath::Clamp(Y,Window.Y,Window.Y+Window.H-Height),Width,Height};
                double Cost=Distance(Item.Center,A)*3.+(Item.Center-A.Center()).Size();
                if(Cost>=Best)return;
                for(const auto& Icon:Slots){
                    const double Gap=Distance(Icon.Center,A);
                    if(Gap<Icon.Hit+4.)Cost+=20000.+(Icon.Hit+4.-Gap)*120.;
                }
                for(const auto& Box:Reserved)Cost+=Overlap(A,Box)*2.;
                for(int I=0;I<Models.Num();I++)
                    Cost+=Overlap(A,Models[I])*(I==Site?3.:.55);
                if(Cost<Best){Best=Cost;Choice=A;}
            };
            for(double S:{-1.,1.})for(int J=-6;J<=6;J++){
                const double Split=.5+J*.15;
                for(P Origin:{Item.Center,Center})for(double Extra:{0.,26.,54.}){
                    const double Gap=(Origin==Center?Radius+33.:Item.Hit+9.)+Extra;
                    Try(Origin.X-Width*Split,Origin.Y+Gap*S-(S<0?Height:0.));
                    Try(Origin.X+Gap*S-(S<0?Width:0.),Origin.Y-Height*Split);
                }
            }
            return Choice;
        }
    };
}
