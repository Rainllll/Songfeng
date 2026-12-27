#include "Battle/Battle.h"

namespace Pine
{
    namespace
    {
        // A shared cutting wheel for the turret, launch and return trip.
        void Rotor(Layer& L,V Center,double Angle,double R,int Path,Col Trim,bool Flying)
        {
            auto& M=L.Solid;
            FinishScope Material(M,Coat::Iron);
            Col Deep=C(0x13353B),Steel=C(0xD8FFEB),Edge=C(Hues[BladeTower]);
            const int Fins=Path==1?6:4;
            const double Hub=R*.33;
            M.Lathe(Center-Up3*8.,Center+Up3*7.,Hub*1.18,Hub,Deep,12);
            M.Arc(Center+Up3*3.,Up3,R*.50,R*.083,Trim,24,0,Tau,5);
            for(int J=0;J<Fins;++J){
                const V X=Dir(Angle+Tau*J/Fins),Y=Up3^X;
                auto Q=[&](double U,double W,double H){return Center+R*(X*U+Y*W+Up3*H);};
                const V Root=Q(.15,-.13,0),Bend=Q(.59,-.26,.02),Outside=Q(.87,-.15,.08);
                const V Corner=Q(.59,.17,.11),Tip=Q(.78,.63,.018),Heel=Q(.2,.15,.035);
                M.Quad(Root,Bend,Corner,Heel,C(0x16715B));
                M.Tri(Bend,Outside,Corner,Steel);
                M.Tri(Outside,Tip,Corner,C(0x94DBC9));
                M.Bar(Root,Bend,R*.045,Trim);
                M.Bar(Bend,Outside,R*.045,Trim);
                M.Bar(Heel,Corner,R*.053,Deep);
                L.Light.Bar(Outside,Tip,R*.038,Steel);
                L.Glow.Bar(Corner,Tip,R*.037,Edge);
                if(Flying)L.Glow.Arc(Tip,Up3,R*.073,R*.028,Edge,7,0,Tau,4);
            }
            M.FinishKind=Coat::Brass;
            M.Lathe(Center+Up3*7,Center+Up3*12,Hub,Hub*.86,Trim,12);
            M.Cylinder(Center+Up3*12,Hub*.72,4,Deep,8);
            L.Glow.Jewel(Center+Up3*15,Hub*.58,13,Angle,Edge,Steel);
            if(Path==2)L.Light.Arc(Center+Up3*11,Up3,Hub*1.47,2.5,C(0xC3FFE8),24,0,Tau,4);
        }

        void Thread(Layer& L,V A,V B,double Age,int Seed,double W,Col Hue)
        {
            const double Dist=(B-A).Size();
            if(Dist<1.)return;
            const int N=FMath::Clamp(FMath::CeilToInt(Dist/33.),3,16);
            const V Side=(Up3^(B-A)).GetSafeNormal();
            const double Flicker=Seed*1.618+FMath::FloorToDouble(Age*28.)*5.1;
            V Last=A;
            for(int I=1;I<=N;I++){
                const double U=I/double(N);
                const double Curve=4.*U*(1.-U);
                const double Wave=Flicker+I*3.89;
                const V Offset=Side*(sin(Wave)*21.)+Up3*(17.+cos(Wave*2.21)*14.);
                const V Point=FMath::Lerp(A,B,U)+Offset*(Curve*FMath::Min(1.,Dist/153.));
                L.Glow.Bar(Last,Point,W,Hue);
                L.Light.Bar(Last+Up3*W,Point+Up3*W,W*.49,C(0xFFF6FF));
                if((I+Seed)%5==0&&I<N){
                    const V Kink=Point+Side*(22.*sin(Wave))+Up3*16.;
                    L.Glow.Bar(Point,Kink,W*.59,Hue);
                    L.Glow.Bar(Kink,Kink+Side*(23.*sin(Wave))-Up3*8.,W*.32,Hue);
                }
                Last=Point;
            }
        }
    }

    void Pass::Arsenal(Layer& L,int Id,V Top,Col Trim)const
    {
        const Tower& A=Towers[Id];auto& M=L.Solid;
        const double Clock=Fighting?Elapsed:T;
        const double Spin=Clock*1.68+Id*.734;
        const double Flash=FMath::Clamp(A.Flash/.145,0.,1.);
        const Col Dark=C(0x18243A),Hue=C(Hues[A.Kind]);
        FinishScope Material(M,Coat::Brass);
        if(A.Kind==LightningTower){
            // Three or four ceramic insulators feeding a suspended thunder pearl.
            const V Core=Top+Up3*67.;
            M.Lathe(Top+Up3*9,Top+Up3*29,42,26,Dark,12);
            M.Cylinder(Top+Up3*27,28,6,Trim,12);
            M.Cone(Top+Up3*32,Core-Up3*14.,18,7,C(0x7F469C),8);
            const int Count=A.Path==1?6:A.Rank>1?4:3;
            for(int I=0;I<Count;++I){
                const V Axis=Dir(Tau*I/Count+.46);
                const V O=Top+Axis*47.+Up3*6.;
                const V Bend=O+Axis*19.+Up3*29.;
                const V Hook=O+Axis*10.+Up3*(A.Path==1?79.:60.);
                M.Cone(O,Bend,11,8,Trim,8);M.Cone(Bend,Hook,8,6,Dark,8);
                for(int J=0;J<3;++J){
                    const V Ring=FMath::Lerp(Bend,Hook,.2+.285*J);
                    M.Cone(Ring-Up3*3,Ring+Up3*3,13,10,J==1?Trim:C(0xB379E1),9);
                }
                M.Cone(Hook-Up3*5,Hook-Axis*10.+Up3*13.,9,1,Trim,6);
                const V Terminal=Hook-Axis*10.+Up3*12.;
                L.Glow.Jewel(Terminal,7.,9.,Spin,Hue,C(0xE4D8FF));
                if(I==int(Clock*3.+Id)%Count||Flash>0.)Thread(L,Terminal,Core,Clock,I+Id,1.9+Flash,Hue);
            }
            const double R=A.Path==2?35.:A.Rank>1?28.:24.;
            M.FinishKind=Coat::Jade;
            M.Ellipsoid(Core,V(R),C(0x8B4FE2),12,7);
            const V Axis=V(.57*cos(Spin),.57*sin(Spin),.82).GetSafeNormal();
            M.FinishKind=Coat::Brass;
            M.Arc(Core,Axis,R+5,3.8,Trim,28);
            L.Light.Arc(Core,Axis,R+10,1.8,Hue,24,0,Tau,4);
            L.Glow.Jewel(Core+Up3*11.,R*.76,R+17.+Flash*19.,-Spin,C(0xF4E8FF),Hue);
            L.Veil.Halo(Core,76.+Flash*63.,Hue,.25+Flash*.34);
            if(A.Path==2)L.Glow.Arc(Core,Up3,R+10.,3.,Hue,26);
        }else{
            const V Hub=Top+Up3*38.;
            const auto* Away=Blades.FindByPredicate([&](const WheelFlight& Blade){return Blade.Source==A.Serial&&Blade.From==Id;});
            const V F=At(Away?(Away->B-Away->A).GetSafeNormal():A.Aim),Side=Up3^F;
            M.Lathe(Top+Up3*10,Top+Up3*22,49,48,Dark,16);
            M.Arc(Top+Up3*21,Up3,46,4,Trim,24);
            M.Cylinder(Top+Up3*19,18,18,Trim,10);
            M.Cylinder(Hub-Up3,14,3,Dark,10);
            L.Light.FlatRing(Flat(Hub),Hub.Z+3.,12.,2.2,Hue,12);
            L.Glow.Jewel(Hub+Up3*2.,7.,6.,Spin,Hue,Trim);
            for(int K:{-1,1}){
                V Rail=Top+Side*(K*23.)+Up3*25.;
                M.Bar(Rail-F*51.,Rail+F*69.,5.,Dark);
                L.Light.Bar(Rail-F*45.+Up3*5.,Rail+F*63.+Up3*5.,2.4,Hue);
                M.Cone(Rail+F*57.,Rail+F*83.,8,1,Trim,5);
            }
            if(!Away)Rotor(L,Hub,Spin*(A.Rank==3?2.3:1.48),63.+A.Rank*5.,A.Path,Trim,false);
            else L.Glow.FlatRing(Flat(Hub),Hub.Z,32.,3.,Hue,18,Spin,Tau*.72);
            if(A.Rank>=2)L.Light.FlatRing(Flat(Hub),Hub.Z-6,57.,3.,Hue,22);
            L.Veil.Halo(Hub+Up3*14.,61.,Hue,.13+Flash*.24);
        }
    }

    void Pass::Ordnance(Layer& L)const
    {
        const Col Violet=C(0xBE80FF),Jade=C(Hues[BladeTower]);
        // Tactical pause re-evaluates the current priority without changing
        // reloads, reservations or the projectile already in flight.
        const bool Tracing=TracingShot();
        if(Tracing){
            const int Focus=TargetFor(Selected);
            const Tower& A=Towers[Selected];
            const P Origin=Sites[Selected];
            auto Dash=[&](P From,P To,Col Dye,double Z){
                const int N=FMath::Max(1,FMath::RoundToInt((To-From).Size()/35.));
                for(int I=0;I<N;++I){
                    const P X=FMath::Lerp(From,To,I/double(N)),Y=FMath::Lerp(From,To,(I+.68)/N);
                    L.Light.Bar(At(X,Z),At(Y,Z),6.5,C(0x122835),2.);
                    L.Light.Bar(At(X,Z+3.),At(Y,Z+3.),4.1,Dye,1.6);
                }
            };
            auto Arrowhead=[&](P AtPoint,P Axis,Col Dye){
                const P Across(-Axis.Y,Axis.X);
                for(int Side:{-1,1}){
                    const P Tail=AtPoint-Axis*26.+Across*18.*Side;
                    L.Light.Bar(At(AtPoint,43),At(Tail,43),9.,C(0x122835),2.);
                    L.Light.Bar(At(AtPoint,47),At(Tail,47),5.7,Dye,2.);
                }
            };
            if(Focus>=0&&A.Kind==LightningTower){
                int Path[ChainLimit];
                const int N=ChainPath(Selected,Focus,Path);
                P From=Origin;
                for(int I=0;I<N;++I){
                    const auto& Target=Army[Path[I]];
                    const P Point=Target.Pos;
                    const double Radius=Target.Kind==3?111.:43.;
                    L.Light.FlatRing(Point,30.,Radius+6.,9.,C(0x331741),24);
                    L.Light.FlatRing(Point,32.,Radius+4.,5.,C(0xE4C6FF),24);
                    Dash(From,Point,Violet,34.);
                    const P Axis=(Point-From).GetSafeNormal();
                    if((Point-From).Size()>95.)Arrowhead(Point-Axis*(Radius+4.),Axis,C(0xFFEBFF));
                    From=Point;
                }
            }else if(Focus>=0){
                const P Far=BladeEnd(Selected,Army[Focus]);
                const P Axis=(Far-Origin).GetSafeNormal(),Side(-Axis.Y,Axis.X);
                const P Wing=Side*BladeWidth(A.Rank,A.Path);
                const Col Gold=C(0xFFDA78);
                Dash(Origin+Wing,Far+Wing,Jade,34.);
                Dash(Far-Wing,Origin-Wing,Gold,34.);
                L.Light.FlatRing(Far,29.,Wing.Size(),10.,C(0x122835),18,atan2(Axis.Y,Axis.X)-Tau*.25,Tau*.5);
                L.Light.FlatRing(Far,32.,Wing.Size(),5.,Gold,18,atan2(Axis.Y,Axis.X)-Tau*.25,Tau*.5);
                for(double U:{.44,.79}){
                    P Mid=FMath::Lerp(Origin,Far,U);
                    Arrowhead(Mid+Wing,Axis,Jade);
                    Arrowhead(Mid-Wing,-Axis,Gold);
                }
            }
        }
        if(!Tracing)for(const auto& Arc:Lightning){
            const double Age=Arc.Age-Arc.Hop*.016;
            if(Age<0.)continue;
            const double Power=FMath::Clamp(1.-Age/.225,0.,1.);
            Thread(L,Arc.A,Arc.B,Age,Arc.Seed,(Arc.Hop?5.1:6.6)*sqrt(Power),Violet);
            L.Veil.Halo(Arc.B,78.*Power,Violet,.59*Power);
            L.Glow.Jewel(Arc.B,16.*Power,41.*Power,Age*24.,C(0xFFF6EE),Violet);
        }
        for(const auto& B:Blades){
            const V Hub=B.Above(B.Time);
            const bool Back=B.Returning();
            const Col Edge=Back?C(0xFFF194):Jade;
            const double R=BladeWidth(B.Rank,B.Path);
            Rotor(L,Hub,B.Time*21.+B.From,R,B.Path,Back?C(0xFFF197):C(0xFDC993),true);
            L.Veil.Halo(Hub+Up3*12.,R*1.49,Edge,.32);
            for(int K=0;K<3;++K){
                const double Angle=Tau*K/3.+B.Time*18.;
                L.Glow.FlatRing(Flat(Hub),Hub.Z+10.,R*1.08,4.5,Edge,10,Angle,.88);
                L.Light.FlatRing(Flat(Hub),Hub.Z+12.,R*1.09,2.4,C(0xFFFFD9),6,Angle+.64,.29);
            }
            L.Veil.Contact(Flat(Hub),18.,R*1.2,C(0x172623),.32);
            const V Wing=(Up3^At((B.B-B.A).GetSafeNormal()))*(R*.72);
            for(int J=0;J<6;++J){
                const double Tail=B.Time-.016*J;
                if(Tail<=0.)break;
                V Here=B.Above(Tail),Last=B.Above(FMath::Max(0.,Tail-.016));
                const double W=1.-J/6.;
                for(int K:{-1,1}){
                    L.Glow.Bar(Here+Wing*(K*W),Last+Wing*(K*(W-1./6.)),W*3.7,Edge);
                }
            }
        }
    }
}
