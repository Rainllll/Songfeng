#include "Battle/Battle.h"
#include "Core/Grove.h"

namespace Pine
{
    void Pass::Particles(Layer& L)const
    {
        auto& G=L.Glow;auto& D=L.Light;
        for(const auto& B:Bolts){
            P Destination=B.B;
            double HeightEnd=38;
            if(B.Kind==0)for(const auto& Unit:Army)if(Unit.Tag==B.Tag){
                Destination=Unit.Pos;HeightEnd=UnitHeight(Unit.Kind)*.43;break;
            }
            auto Arc=[&](double U){
                U=FMath::Clamp(U,0.,1.);
                return At(FMath::Lerp(B.A,Destination,U),FMath::Lerp(B.Height,HeightEnd,U)+sin(U*UE_DOUBLE_PI)*(B.Kind==1?215.:27.));
            };
            double Age=B.Time/B.Duration;
            V O=Arc(Age);
            Col Tint=C(Hues[B.Kind]);
            L.Veil.Halo(O+Up3*6,B.Kind==1?62:31,Tint,.27);
            if(B.Kind==0){
                V Back=Arc(Age-.22);
                G.Bar(Back,O,B.Path==2?5:3,Tint);
                G.Cone(O,O+(O-Back).GetSafeNormal()*22,9,0,C(0xFFFCBF),5);
            }else{
                double R=B.Kind==1?18:12;
                for(int k=0;k<5;k++)G.Cone(Arc(Age-.056*(k+1)),Arc(Age-.056*k),R*(5-k)*.11,R*(6-k)*.11,Tint,5);
                if(B.Kind==1){
                    L.Solid.Ellipsoid(O,V(23,23,23),C(0x492433),8,4);
                    G.Arc(O,V(.6,.7,.3).GetSafeNormal(),21,5,C(0xFF7F34),11);
                }else G.Jewel(O,R,R*1.55,T*17,Tint,C(0xDDFFFF));
            }
        }
        for(const auto& B:Patches){
            const double Alpha0=FMath::Min(1.,B.Left*2.);
            P O=B.Point;
            L.Veil.Contact(O,5.5,166,C(0xFD5116),.47*Alpha0);
            D.FlatRing(O,6,151,4,C(0xED5C26),42);
            for(int i=0;i<19;i++){
                double U=FMath::Frac(T*1.75+i*.377);
                V A=At(O,9)+Dir(i*2.4)*(34+(i*37)%117);
                G.Cone(A,A+Up3*((1.-U)*66*Alpha0)+V(10,4,0),13.*(1.-U),.1,i%2?C(0xFF621C):C(0xFFBE40),5);
            }
        }
        for(const auto& E:FX){
            double U=E.Age/E.Lifetime,A=1.-U,Q=1.-A*A,R=E.Radius;
            Col Tint=E.Tint;
            P Origin=E.Point;
            if(E.Type==Ascend){
                G.FlatRing(Origin,28,R*(.62+.55*Q),1.+8.*A,Tint,56);
                for(int i=0;i<12;i++){
                    P F=Ray(i*Tau/12.+.34*Q);
                    V Glimmer=At(Origin+F*(R*(.76+.075*sin(i*7.+Q*5.))),41.+Q*(147.+(i*37)%102));
                    G.Cone(Glimmer-Up3*(14.+38.*A),Glimmer,.4,3.*A,Tint,5);
                    if(A>.16)G.Jewel(Glimmer,4.*A,9.*A,T+i,Tint,C(0xFFF0B6));
                }
                continue;
            }
            bool Frost=E.Type==Flurry || E.Type==ShardBreak;
            bool Big=E.Type==Meteor || E.Type==Blast;
            bool Fireball=E.Type==Thud || Big;
            if(Fireball||Frost){
                L.Veil.Contact(Origin,8,R*(.52+.66*Q),Tint,.43*A);
                L.Veil.Halo(At(Origin,38),FMath::Max(45.,R)*(.8+.41*Q),Tint,.32*A);
            }
            if(E.Type==Meteor && U<.217){
                V Q0=At(Origin,40)+V(-240,55,860)*FMath::Square(1.-U/.217);
                L.Veil.Halo(Q0,183,C(0xFF7538),.53);
                G.Cone(Q0,Q0+V(-110,14,383),66,1,C(0xFF6533),10);
                G.Ellipsoid(Q0,V(70,70,76),C(0xFFE576),8,5);
            }
            if(E.Type!=Spark&&E.Type!=Reward){
                G.FlatRing(Origin,14,R*(.23+.77*Q),1.+A*(Big?19:9),Tint,32);
                if(Fireball||Frost)D.FlatRing(Origin,16,R*Q*.78,1.+10.*A,Tint,20);
            }
            if(Fireball){
                const double Peak=R*(Big?.28:.41)*sin(UE_DOUBLE_PI*FMath::Min(1.,U*1.68));
                if(Peak>1){
                    G.Ellipsoid(At(Origin,23),V(Peak,Peak,Peak*.95),C(0xFFB535),9,4);
                    G.Ellipsoid(At(Origin,41),V(Peak*.72,Peak*.72,Peak*.84),C(0xFFDE8C),7,4);
                }
            }
            int Count=Big?22:Fireball||Frost?13:E.Type==Spark?4:E.Type==Reward&&R<100?4:8;
            for(int i=0;i<Count;i++){
                double Angle=i*2.4+Origin.Y*.02;
                V Dir0=Dir(Angle);
                V O=At(Origin,21)+Dir0*(R*Q*(.58+.49*sin(i*8.31)));
                O.Z+=4*U*A*(36+R*(.25+(i%5)*.13));
                if(E.Type==Reward){
                    O.Z+=71+38*U;
                    G.Cylinder(O,3+6*A,4,Tint,6);
                }else if(Frost){
                    G.Jewel(O,9*A,32*A,Angle+T,Tint,C(0xFFFFFF));
                }else{
                    if(E.Type==Spark)O.Z+=45;
                    G.Cone(O-(Dir0+Up3*.3)*A*(Big?85:21),O,1,A*(Big?15:7),Tint,5);
                }
            }
        }
    }

    void Pass::Animate(Layer& L)const
    {
        auto& D=L.Light;auto& G=L.Glow;
        TGuardValue<bool> SolidPacking(L.Solid.Compact,true);
        TGuardValue<bool> LightPacking(D.Compact,true);
        TGuardValue<bool> GlowPacking(G.Compact,true);
        Grove::Pennant(L.Solid,At(Road.Last())+V(101,0,478),1.35,T,C(0xE93626));
        if(Twin())WinterAir(L);
        else{
            // The stream powers a small timber wheel below the bridge.
            {
                Mesh& M=L.Solid;V Axle=V(1,.29,0).GetSafeNormal(),Flow=Up3^Axle;
                V Center(-1317,55,85);
                Col Wood=C(0x99502B),Rim=C(0x623329),Edge=C(0xDFAB66);
                FinishScope Timber(M,Coat::Wood);
                M.Lathe(Center-Axle*107,Center+Axle*97,14,14,Rim,12);
                for(int s:{-1,1}){
                    V Hub=Center+Axle*(s*24.);
                    M.Arc(Hub,Axle,82,7,Rim,30,0,Tau,6);
                    M.Arc(Hub,Axle,64,4.8,Wood,30,0,Tau,5);
                    M.Arc(Hub+Axle*(s*6.),Axle,84,2.5,Edge,18,0,Tau,4);
                    M.Lathe(Hub-Axle*12,Hub+Axle*12,23,23,Wood,14);
                    M.Lathe(Hub+Axle*(12*s),Hub+Axle*(17*s),23,20,Edge,14);
                    for(int j=0;j<6;j++){
                        double Angle=.7*T+Tau*j/6.;
                        M.Bar(Hub,Hub+(Flow*sin(Angle)-Up3*cos(Angle))*84,4.5,Wood);
                    }
                }
                for(int j=0;j<12;j++){
                    double Angle=.7*T+Tau*j/12.;
                    const V Radius=Flow*sin(Angle)-Up3*cos(Angle);
                    const V O=Center+Radius*88;
                    // Each paddle turns about its axle with the rim.
                    const FQuat Spin(Axle,Angle);
                    M.Rounded(O,V(38,4.5,15),2.6,Mix(Wood,Edge,float(.09+.12*sin(j*3.))),(Spin*Axle.Rotation().Quaternion()).Rotator());
                    M.Bar(O-Axle*39+Radius*14,O+Axle*39+Radius*14,2.4,Edge);
                    for(int k:{-1,1})M.Cone(O+Axle*k*27,O+Axle*k*36,5,3.5,Edge,6);
                }
                for(int j=0;j<11;j++){
                    double U=FMath::Frac(j*.618+T*1.1);
                    V O=Center-Up3*82+Flow*(44+U*85)+V(25*sin(j*1.4),0,32*U*(1.-U));
                    D.Bar(O,O+Flow*(8.+6.*U),2,C(0xAAF2DC),1.);
                }
            }
            for(int j=0;j<50;j++){
                double Y=FMath::Fmod(j*233.+T*74.,2300.)-1150.;
                V O(-1194-131*sin((Y+410)*.0036)+66*sin(j*2.7),Y,-1);
                V F(-.46*cos((Y+410)*.0036),1,0);
                const double Glint=.5+.5*sin(T*3+j);
                D.Bar(O,O+F*(6+20*Glint),1.1+Glint,C(0x7DE9E2),.25);
                if(j%4==0&&Glint>.7){
                    const double Size=16.*(Glint-.7);
                    G.Bar(O-F*Size*1.5,O+F*Size*1.5,Size*.32,C(0xCFF4E9));
                    G.Bar(O-AxisE*Size,O+AxisE*Size,Size*.27,C(0xCAECDD));
                }
            }
            for(int j=0;j<37;j++){
                double A=T*(1.37+.25*cos(j))+j*4.1;
                V O(FMath::Fmod(j*431.+T*53,3900.)-1950,990*cos(j*6.5)+25*sin(A),105+80*sin(A*.54));
                const V Stem=V(12.,5*sin(A),7*cos(A)),Wing=V(1.,6*cos(A),6*sin(A));
                const Col Leaf=C(j%3==0?0xCF5926:j%3==1?0xFFC359:0xFFD964);
                L.Solid.Gradient(O-Stem,O-Wing,O+Stem,Leaf*.67f,Leaf,Leaf*1.28f);
                L.Solid.Gradient(O-Stem,O+Stem,O+Wing+Up3*3,Leaf*.67f,Leaf*1.28f,Leaf);
                if(j%5==0)L.Veil.Halo(O,16.,C(0xFFC155),.15);
            }
        }
        for(int j=0;j<Towers.Num();j++)Model(L,j);
        if(!Fallen.IsEmpty())DrawFallen(L);
        for(const auto& A:Army){
            Marcher(L,A);
            if(A.Stun>0||A.Mark>0){
                V Head=At(A.Pos,UnitHeight(A.Kind)-7);
                for(int k=0;k<3;k++)G.Jewel(Head+Dir(T*6+k*Tau/3.)*33,6,12,T,A.Stun>0?C(0xFFF270):C(0x76CBFF),C(0xFFFEFC));
            }
        }
        if(!Preview && End==Playing){
            int Id=RangeSite();
            if(Casting&&Ground.SizeSquared()<1.0e7){
                Col Tint=StrikeCount(Ground)>0?C(0xFF7635):C(0xFFCB7C);
                G.FlatRing(Ground,29,SkillRadius,7,Tint,72);
                for(int k=0;k<8;k++)D.FlatRing(Ground,27,SkillRadius-18,7,Tint,8,T*.54+k*Tau/8,Tau/11.);
                for(int j=0;j<4;j++){
                    P A=Ray(j*Tau*.25);
                    G.Bar(At(Ground+A*27,27),At(Ground+A*79,27),5,Tint);
                }
                for(const auto& A:Army)if((A.Pos-Ground).SizeSquared()<=SkillRadius*SkillRadius)
                    G.FlatRing(A.Pos,31,A.Kind==3?97.:55.,5,Tint,22);
            }else if(!Casting && Sites.IsValidIndex(Id) && (Armed||Compare||SiteMenu>=0||Towers[Id].Kind>=0)){
                const auto& A=Towers[Id];P S=Sites[Id];double R=Reach(Id);
                Col Dye=A.Kind<0&&Coins<Types[VisibleKind()].Cost?C(0xFF7265):C(Hues[A.Kind<0?VisibleKind():A.Kind]);
                const Col Outline=C(0x1A3842);
                if(Id==Selected&&PreviewUpgrade&&CanUpgrade(Id)){
                    const double PreviewRadius=Offer(Id).Range;
                    for(int k=0;k<48;k++)
                        D.FlatRing(S,17,PreviewRadius,4.,C(0x8AEBD1),3,k*Tau/48.,Tau/77.);
                }
                D.FlatRing(S,16,R+4,12,Outline,112);
                D.FlatRing(S,19,R+1,6,Dye,112);
                for(int i=0;i<6;i++)G.FlatRing(S,21,R,6,Dye,6,T*.24+i*Tau/6.,Tau*.032);
                auto H=[](P Q){return Q.X>-1370&&Q.X<-1014?28.:7.;};
                const bool Tracing=TracingShot();
                if(!Tracing)for(int Entry=0;Entry<Routes();++Entry)for(double d=0;d<SectionLength(Entry);d+=19.){
                    P A0=Locate(d,Entry),B0=Locate(FMath::Min(d+19.,SectionLength(Entry)),Entry);
                    if((A0-S).SizeSquared()>R*R)continue;
                    D.Bar(At(A0,H(A0)),At(B0,H(B0)),15,Outline,1.);
                    D.Bar(At(A0,H(A0)+2),At(B0,H(B0)+2),8,Dye,1.);
                }
                if(!Tracing&&A.Kind>=0&&A.Tracking>0){
                    for(const auto& Unit:Army)if(Unit.Tag==A.Tracking){
                        const P Point=Unit.Pos;
                        double Size=Unit.Kind==3?121.:68.;
                        for(int j=0;j<4;j++){
                            double Anchor=T*.8+j*Tau/4.;
                            G.FlatRing(Point,32,Size,7,Dye,6,Anchor,Tau*.17);
                            P Spoke=Ray(Anchor+Tau*.085);
                            G.Bar(At(Point+Spoke*Size,35),At(Point+Spoke*(Size+21),35),5,Dye,1.);
                        }
                    }
                }
                if(!Tracing)for(int Entry=0;Entry<Routes();++Entry)for(double d=FMath::Fmod(T*122.,186.);d<SectionLength(Entry)-18;d+=186.){
                    P Q=Locate(d,Entry);if((Q-S).SizeSquared()>R*R)continue;
                    V O=At(Q,H(Q)+5);V F=At(PathDirection(d,Entry));
                    for(int s:{-1,1})G.Bar(O-F*14+(Up3^F)*19*s,O+F*12,5,C(0xFFFBE0),1.);
                }
            }
            if(!Fighting && Round==0 && Id<0){
                for(int Entry=0;Entry<Routes();++Entry)for(int j=0;j<3;j++){
                    V Head=At(Locate(125+j*61+FMath::Fmod(T*97.,180.),Entry),34);
                    for(int k:{-1,1})G.Bar(Head+V(-28,24*k,0),Head,6,Twin()?C(RouteColors[Entry]):C(0xFFF684));
                }
            }
        }
        Particles(L);
        Ordnance(L);
    }
}
