#include "Scene/Landscape.h"
#include "Scene/Pavilion.h"
#include "Core/Grove.h"

namespace Pine::Garden
{
    namespace
    {
        const Col Rime=C(0xEDF8FF),Shale=C(0x40526B),Twigs=C(0x512C35);
        // Red winter plum trees punctuate the cool perimeter and mark the two bridges.
        void Plum(Mesh& M,V O,double H,double Angle)
        {
            FinishScope Style(M,Coat::Wood);
            const V Fork=O+(Up3*.39+Dir(Angle)*.093)*H;
            M.Cone(O-Up3*8,Fork,H*.062,H*.041,Twigs,7);
            for(int j=0;j<5;++j){
                const V F=Dir(Angle+j*2.4),Right=Up3^F;
                const V Elbow=Fork+(F*.22+Up3*(.081+j*.055))*H;
                M.Cone(Fork,Elbow,H*.037,H*.021,Twigs,6);
                M.Bar(Fork+Up3*.036*H,Elbow+Up3*.023*H,H*.013,Rime);
                for(int k:{-1,1}){
                    const V End=Elbow+(F*.11+Right*(k*.145)+Up3*(.16+.057*k))*H;
                    M.Cone(Elbow,End,H*.024,H*.009,Twigs,5);
                    for(int i=0;i<6;++i){
                        const V Q=End+Dir(i*2.4+j)*(.029+.018*i)*H+Up3*(.044*H*sin(i*3.91+k));
                        const double Size=H*(i%2?.057:.092);
                        const Col Petals=Mix(C(0x9F193A),C(0xFF706D),float(.42+.37*cos(i*2.+j+k)));
                        M.Ellipsoid(Q,V(1,.86,.84)*Size,Petals,6,3);
                        if((j+i)%3==0)M.Ellipsoid(Q+Up3*.65*Size,V(.87,.69,.39)*Size,Rime,6,3);
                    }
                }
            }
        }

        void Beacon(Layer& L,V O,double S)
        {
            auto& M=L.Solid;
            FinishScope Surface(M,Coat::Stone);
            M.Cone(O,O+Up3*22*S,38*S,29*S,Shale,8);
            M.Cone(O+Up3*19*S,O+Up3*72*S,16*S,13*S,C(0x86959D),6);
            M.Cylinder(O+Up3*71*S,32*S,8*S,Shale,8);
            L.Light.Box(O+Up3*97*S,V(17,17,20)*S,C(0xFFBE59));
            for(int i:{-1,1})for(int j:{-1,1})
                M.Cylinder(O+V(i*18,j*18,78)*S,3.5*S,42*S,Twigs,5);
            Decor::Roof(M,O+Up3*119*S,40*S,40*S,33*S,Decor::Tile,true);
            L.Veil.Halo(O+Up3*96*S+AxisS*18*S,97*S,C(0xFF9C37),.42);
        }
    }

    void Landscape::WinterWoods()
    {
        Rand.Initialize(49193);
        const P Shrine(1260,-742);
        const P Plums[]={{-1496,-170},{-1467,797},{-776,-908},{-518,755},
            {645,-833},{994,-715},{1309,846},{-1570,-995},{-923,852}};
        for(int j=0;j<77;j++){
            const double A=j*2.399;
            const P Q(cos(A)*R(1930,2570),sin(A)*R(1190,1940));
            if(FMath::Abs(Q.X-River(Q.Y))<222.||RoadGap(Q)<364.||(Q-Board.Road.Last()).Size()<611.)continue;
            Stone(At(Q,-31.),R(126,249),R(213,579)*(Q.Y>0?.49:1.),A,Mix(Shale,C(0x788DA8),float(R(.17,.84))));
        }
        // Clear sightlines down both ramps. Tall trees only grow outside the playable area.
        for(int y=-13;y<=11;++y)for(int x=-17;x<=17;++x){
            P Q(x*125.+R(-41,41),y*126.+R(-45,45));
            const double Bound=FMath::Max(FMath::Abs(Q.X)/1570.,FMath::Abs(Q.Y)/940.);
            const double Path=RoadGap(Q);
            if(Path<(Q.Y>0?265.:211.)||TowerGap(Q)<249.||FMath::Abs(Q.X-River(Q.Y))<159.||
               (Q-Board.Road.Last()).Size()<359.||(Q-Shrine).Size()<225.)continue;
            bool Clear=true;
            for(P Site:Plums)if((Q-Site).Size()<128.)Clear=false;
            if(!Clear||(Bound<.81&&R(0,1)>.28)||(Bound<1.02&&R(0,1)>.81))continue;
            const double H=R(191,377)*(Bound>.83?FMath::Clamp(Bound,.76,1.26):.51)*(Q.Y>650?.70:1.);
            const Col Needles=Mix(C(0x0D3548),C(0x1A7565),float(R(.03,.96)));
            Grove::PineTree(M,At(Q,Rise(Q)-3.),H,Needles,R(0,1)>.20);
            Shadow(Q,H*.64,.89);
        }
        for(P Q:Plums){
            const double H=R(184,271);
            Plum(M,At(Q,Rise(Q)-2),H,R(0,Tau));
            Shadow(Q,H*.71,.75);
        }
        for(int i=0;i<1140;++i){
            const P Q(R(-1790,1750),R(-1130,1060));
            if(RoadGap(Q)<128||TowerGap(Q)<143||FMath::Abs(Q.X-River(Q.Y))<127||
                (Q-Board.Road.Last()).Size()<321.||(Q-Shrine).Size()<162.)continue;
            V O=At(Q,Rise(Q));
            const double F=R(0,1),A=R(0,Tau);
            if(F<.27){
                const double W=R(9,44);
                Stone(O-Up3*2,W,W*R(.51,1.28),A,Mix(Shale,C(0x84989C),float(R(.17,.66))));
                Stone(O+Dir(A)*W*1.25,W*.49,W*.41,A+.4,Shale);
            }else if(F<.51){
                const double W=R(12,46);
                M.Ellipsoid(O,V(W,W*.67,W*.23),Rime,8,3);
                Shadow(Q,W*1.32,.36);
            }else{
                Grove::Tuft(M,O,1.12,C(0x477678));
                if(F>.89)for(int j=0;j<4;++j){
                    const V Head=O+Dir(A+j*1.57)*R(6,13)+Up3*R(10,23);
                    M.Bar(O,Head,1.3,Twigs);
                    M.Ellipsoid(Head,V(5,5,5),C(0xD43236),6,3);
                }
            }
        }
        const V Mount=At(Shrine,Rise(Shrine));
        Stone(Mount,158,62,.8,Shale);
        Decor::Watch(Art,Mount+Up3*51,1.03,true);
        Grove::Fence(M,Mount+V(-169,143,3),Mount+V(184,143,3),Decor::Lacquer,.94);
        Grove::Fence(M,V(234,766,0),V(692,766,0),Decor::Lacquer,.84);
        for(const P& Q:{P(-965,-781),P(-968,534),P(-108,755),P(767,710),P(1219,-373),P(945,-772)}){
            Beacon(Art,At(Q,Rise(Q)),.86);
            Shadow(Q,72,.76);
        }
    }

    void Landscape::Junction()
    {
        FinishScope Surface(M,Coat::Road);
        const P Site=Board.SouthRoad.Last();
        const V O=At(Site,2.8);
        M.Cylinder(O-Up3*5,120,5,C(0x68504A),24);
        M.Cylinder(O,110,1,C(0xCBA67D),24);
        for(int j=0;j<24;++j){
            const V A=Dir(Tau*j/24.),B=Dir(Tau*(j+.95)/24.);
            M.Quad(O+A*95,O+A*118,B*118+O,B*95+O,j%2?C(0x947967):C(0xB39270));
        }
        M.FlatRing(Site,4.2,92,4,C(0xEAC28A),48);
        M.FlatRing(Site,4.2,69,3,C(0x8A624D),48);
        // Flush brass inlay. Two incoming lines become one eastbound arrow.
        for(int Sign:{-1,1}){
            const V Base=O+Up3*2.;
            M.Bar(Base+V(-49,40*Sign,0),Base-V(16,0,0),5.8,C(0x875032),.45);
            M.Bar(Base+V(20,21*Sign,0),Base+V(46,0,0),5.8,C(0x875032),.45);
        }
        M.Bar(O+V(-16,0,2),O+V(45,0,2),5.8,C(0x875032),.45);
    }
}

namespace Pine
{
    void Pass::WinterAir(Layer& L)const
    {
        for(int j=0;j<53;++j){
            const double Y=FMath::Fmod(j*179.+T*53.,2450.)-1225.;
            const V O(Garden::Glacier(Y)+57*cos(3.8*j),Y,-1.4);
            const double Glow=.5+.5*sin(T*2.3+j);
            L.Light.Bar(O,O+AxisS*(7+22*Glow),1.+Glow,C(0x9BE4FF),.34);
        }
        // Different heights and drift rates give flakes depth as the camera moves.
        for(int j=0;j<286;++j){
            const double Wind=T*(.61+.28*cos(j))+j*4.13;
            const double Progress=FMath::Frac(j*.618034+T*(.15+.024*sin(3.4*j)));
            const V O(FMath::Fmod(j*461.+T*27.,3930.)-1965.+29.*sin(Wind),
                1230.*sin(j*5.1)+19.*cos(Wind*.68),529.*(1.-Progress));
            const double S=(2.1+1.8*sin(j*1.29))*FMath::Min(1.,8.*FMath::Min(Progress,1.-Progress));
            if(S<.65)continue;
            L.Light.Quad(O-AxisE*S,O+AxisS*S*.8-Up3*S*.6,O+AxisE*S,O-AxisS*S*.8+Up3*S*.6,C(0xF5FEFF));
            if(j%13==0)L.Veil.Halo(O,S*3.9,C(0xCEEDFF),.21);
        }
    }
}
