#include "Scene/Fall.h"

namespace Pine
{
    void Pass::DrawFallen(Layer& L)const
    {
        // The disintegration pass edits individual faces in place.
        TGuardValue<bool> SolidPacking(L.Solid.Compact,false);
        TGuardValue<bool> LightPacking(L.Light.Compact,false);
        TGuardValue<bool> GlowPacking(L.Glow.Compact,false);
        for(const auto& Fall:Fallen){
            const Mob& Body=Fall.Body;
            const double Bridge=BridgeY(Body.Entry);
            const bool GiantBody=Body.Kind==3,Ice=Fall.Frost();
            const double Scale=GiantBody?2.75:Body.Kind==2?1.34:1.;
            const double U=Motion::Unit(Fall.Age/Fall.Land);
            const double Rest=Fall.Age-Fall.Land;
            const double Dissolve=Motion::Unit((Fall.Age-Fall.Fade)/(Fall.Life-Fall.Fade));
            const P Hip=Body.Pos+Fall.Slide*(1.-FMath::Square(1.-Motion::Unit(Fall.Age/(Fall.Land+.12))));
            const P Point=Hip+Fall.Heading*(17.*Scale*Motion::Ease(U));
            const double Radius=(29.-11.*sin(UE_DOUBLE_PI*U))*Scale*(1.-Motion::Ease(Dissolve));
            if(Radius>1.){
                L.Veil.Contact(Point,Motion::Deck(Point,Bridge)+1.38,Radius*1.51,C(0x352132),.54);
                if(U>.53){
                    const P Head=Point+Fall.Heading*(21.*Scale*Motion::Ease((U-.53)/.47));
                    L.Veil.Contact(Head,Motion::Deck(Head,Bridge)+1.38,Radius*1.25,C(0x322331),.42);
                }
            }
            Marcher(L,Body,&Fall);
            // The smaller dust arcs start on contact, after the hit and reward flashes.
            const double DustTime=GiantBody?.49:.31;
            if(Rest>=0.&&Rest<DustTime){
                const double Step=Rest/DustTime,A=1.-Step;
                const int Count=GiantBody?16:7;
                const double Angle=Body.Tag*.341;
                for(int j=0;j<Count;++j){
                    const P Out=Ray(j*Tau/Count+Angle);
                    const P DustAt=Point+Out*Scale*(25.+(1.-A*A)*(24.+(j*17)%29));
                    const double Up=Step*A*4.;
                    const V O=At(DustAt,Motion::Deck(DustAt,Bridge)+3.+Scale*Up*(7.+(j*11)%25));
                    const double R=(4.+j%4)*Scale*sqrt(A);
                    if(Ice)L.Glow.Jewel(O,R*.67,R*1.9,Angle+Step*4.,C(0x46D9FA),C(0xCEFFFF));
                    else L.Solid.Ellipsoid(O,V(R*1.2,R,R*.86),C(j%3==0?0x98644A:0xE5AD71),5,3);
                }
                if(GiantBody){
                    for(int j=0;j<5;j++)
                        L.Light.FlatRing(Point,Motion::Deck(Point,Bridge)+4,76.+155.*(1.-A*A),1.+9.*A,C(0xFFD17C),8,j*Tau/5.+.2,.76);
                }
            }
            if(Dissolve>0.){
                const Col Tint=C(Ice?0x64E7FF:0xFFAD42);
                for(int j=0;j<(GiantBody?19:7);++j){
                    const double V0=Motion::Unit((Dissolve-(j%4)*.061)/.808);
                    if(V0<=0.||V0>=1.)continue;
                    const P Pos=Point+Ray(Body.Tag+j*2.4)*Scale*(12.+(j*7)%24)+P(18.,6.)*V0;
                    const V O=At(Pos,Motion::Deck(Pos,Bridge)+Scale*(15.+V0*(33.+(j*11)%41)));
                    const double R=(2.+(j%3))*Scale*sin(V0*UE_DOUBLE_PI);
                    L.Glow.Jewel(O,R,R*1.8,j+4*V0,Tint,C(Ice?0xDCFFFF:0xFFF4AF));
                }
            }
        }
    }
}
