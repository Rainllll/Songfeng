#include "Scene/Gait.h"
#include "Battle/Stride.h"

namespace Pine::Motion
{
    namespace
    {
        struct Track
        {
            const Pass& Field;
            int Entry;
            double Lane,Bridge,Radius;
            P Point(double D)const{
                const double End=Field.RouteLength(Entry);
                if(D<0)return Field.Locate(0,Entry)+Field.PathDirection(0,Entry)*D;
                if(D>End)return Field.Locate(End,Entry)+Field.PathDirection(End,Entry)*(D-End);
                return Field.Locate(D,Entry);
            }
            // Round the road's corners in the same space as the paving stones.
            P Facing(double D)const{return (Point(D+Radius)-Point(D-Radius)).GetSafeNormal();}
            P Center(double D,P Front,double Across)const{
                const double R=Radius*.55;
                return (Point(D-R)+Point(D)*2.+Point(D+R))*.25+P(-Front.Y,Front.X)*(Lane+Across);
            }
            V Plant(double D,int Sign,double Width,double Toe,V& Direction)const{
                P Ahead=Facing(D);
                const P Spot=Center(D,Ahead,Sign*Width);
                Direction=At(Ahead);
                const double Z=FMath::Max3(Deck(Spot,Bridge),Deck(Spot+Ahead*Toe,Bridge),Deck(Spot-Ahead*(.58*Toe),Bridge));
                return At(Spot,Z+.35);
            }
        };
    }

    Gait::Gait(const Pass& Field,const Mob& A)
    {
        const int Kind=A.Kind;
        const bool Giant=Kind==3,Runner=Kind==1,Guard=Kind==2;
        const Stride Step(A);
        const double D=A.Dist;
        const Track Road{Field,A.Entry,Field.Preview?0.:A.Lane,Field.BridgeY(A.Entry),Giant?124.:85.};
        const P Ahead=Road.Facing(D);
        F=At(Ahead);S=Up3^F;
        const double Beats=Step.Beats(D),Phase=Beats*UE_DOUBLE_PI;
        const double Weight=FMath::Frac(Beats);
        const P Later=Road.Facing(D+Road.Radius);
        Turn=FMath::Clamp(At(Later)|S,-.75,.75);
        Swing=cos(Phase-.06);
        Load=sin(Phase-(Giant?.42:.16));
        Trail=sin(Phase-.87);
        Pulse=-cos(2.*Phase-(Runner?2.13:Giant?.98:.57));
        Drive=Runner?.235:Guard?.075:Giant?(A.Angry?.154:.082):.11;

        // A foot's world anchor is constant from heel strike to toe-off.
        // The next anchor is evaluated on the same lane, even around bends.
        const double Width=Giant?36.:Guard?16.3:Runner?9.:12.;
        const double Toe=Giant?37.:Guard?14.:11.;
        const double Lift=Giant?22.:Runner?16.:Guard?12.:10.;
        double SupportZ=0.,Mass=0.;
        for(int k:{-1,1}){
            Foot& Footing=Feet[k>0];
            const double U=FMath::Frac(.5*Beats+(k<0?.5:0.));
            const double Anchor=D+Step.Step*(Step.Support-2.*U);
            const double SwingTime=Unit((U-Step.Support)/(1.-Step.Support));
            const double Blend=Ease(SwingTime);
            const double Arc=FMath::Square(sin(SwingTime*UE_DOUBLE_PI));
            Footing.Phase=U;Footing.Planted=U<=Step.Support;
            V StartDir,EndDir;
            const V Start=Road.Plant(Anchor,k,Width,Toe,StartDir);
            const V End=Road.Plant(Anchor+2.*Step.Step,k,Width,Toe,EndDir);
            Footing.Forward=FMath::Lerp(StartDir,EndDir,Blend).GetSafeNormal();
            Footing.Lift=Lift*Arc*(1.+.24*sin(Tau*SwingTime));
            Footing.Pitch=Arc*((Runner?.46:Giant?.095:.27)+(Runner?.68:Giant?.19:.44)*cos(UE_DOUBLE_PI*SwingTime));
            Footing.Sole=FMath::Lerp(Start,End,Blend)+S*(Arc*k*Width*.18);
            // Shift load smoothly across the two stationary heels on steps
            // and at the ends of the wooden bridges.
            const double Bearing=.04+FMath::Square(.5+.5*cos(Tau*(U-.5*Step.Support)));
            SupportZ+=Footing.Sole.Z*Bearing;Mass+=Bearing;
        }
        const double Sway=Giant?10.:Runner?1.95:Guard?4.35:3.25;
        const double Rise=Giant?6.4:Runner?3.75:Guard?2.85:2.35;
        const double Compression=Giant?6.5*FMath::Square(1.-Ease(Weight/.34))*sin(Weight*8.):0.;
        Origin=At(Road.Center(D,Ahead,0),SupportZ/Mass+(Giant?3.:5.)+Rise*Pulse-Compression)
            +S*(Sway*Load)+F*(Rise*.34*sin(2.*Phase));
        const double Yaw=Swing*(Runner?.235:Giant?.136:Guard?.126:.184);
        const double Roll=Load*(Giant?.063:Guard?.06:.045);
        Hips=FQuat(Up3,-Yaw*.88)*FQuat(F,Roll*.8);
        Chest=FQuat(Up3,Yaw+Turn*.18)*FQuat(S,Drive-.046*Pulse)*FQuat(F,-Roll-Turn*(Runner?.31:.12));
        Look=FQuat(Up3,Turn*.56+.23*Yaw)*FQuat(S,Drive*.32-.029*sin(2.*Phase-.48))*FQuat(F,-.43*Roll-Turn*.1);
    }

    V Hinge(V Root,V Tip,V Pole,double Link)
    {
        const V Axis=Tip-Root;
        const V Along=Axis.GetSafeNormal();
        const V Bend=(Pole-Along*(Pole|Along)).GetSafeNormal();
        // A small minimum bend avoids the knee popping through a straight
        // line on the outer lane or when stepping off a raised plank.
        const double Slack=Link*Link-.25*Axis.SizeSquared();
        const double Soft=.055*Link*Link;
        return (Root+Tip)*.5+Bend*sqrt(.5*(Slack+sqrt(Slack*Slack+Soft*Soft)));
    }

    void Foot::Shade(Layer& L,double Size)const
    {
        const double Alpha=.52/(1.+Lift*.195);
        L.Veil.Haze(Sole+Up3*1.12,Forward*Size,(Up3^Forward)*Size*.72,C(0x21131B),Alpha,9);
    }
}
