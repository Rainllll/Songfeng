#include "Scene/Landscape.h"
#include "Core/Grove.h"

namespace Pine::Garden
{
    double Landscape::RoadGap(P Q)const
    {
        double Best=1.e14;
        for(int Entry=0;Entry<Board.Routes();++Entry){
            const auto& Path=Entry?Board.SouthRoad:Board.Road;
            for(int i=1;i<Path.Num();i++){
                const P A=Path[i-1],Step=Path[i]-A;
                Best=FMath::Min(Best,(A+Step*Saturate(((Q-A)|Step)/Step.SizeSquared())-Q).SizeSquared());
            }
        }
        return sqrt(Best);
    }
    double Landscape::TowerGap(P Q)const
    {
        double Best=1.e14;
        for(const P& Site:Board.Sites)Best=FMath::Min(Best,(Q-Site).SizeSquared());
        return sqrt(Best);
    }
    double Landscape::Rise(P Q)const
    {
        const double X=Q.X,Y=Q.Y;
        const double D=FMath::Max(FMath::Abs(X)/1690.,FMath::Abs(Y)/1130.);
        const double Far=Ramp(.58,1.48,D);
        if(Far<.003)return -6.;
        double Fade=Ramp(175.,460.,RoadGap(Q))*Ramp(140.,415.,TowerGap(Q));
        Fade*=Ramp(116.,303.,FMath::Abs(X-River(Y)))*Ramp(335.,567.,(Q-Board.Road.Last()).Size());
        const double Form=101.+44.*sin(X*.007+Y*.005)+21.*cos(X*.011-Y*.013);
        return -6.+Far*Fade*Form;
    }
    void Landscape::Meadow()
    {
        FinishScope Surface(M,Board.Twin()?Coat::Clay:Coat::Meadow);
        M.Box({0,0,-136},{4800,3590,93},C(0x30533F));
        struct Sample {V Pt;Col Hue;};
        constexpr int Xn=85,Yn=62;
        constexpr int Width=2*Xn+1;
        TArray<Sample> Field;
        Field.Reserve(Width*(2*Yn+1));
        for(int y=-Yn;y<=Yn;y++)for(int x=-Xn;x<=Xn;x++){
            const P Q(x*28.,y*28.);
            const double CreekDist=FMath::Abs(Q.X-River(Q.Y));
            const double Hill=Rise(Q);
            const double Wood=Ramp(.64,1.24,FMath::Max(FMath::Abs(Q.X)/1620.,FMath::Abs(Q.Y)/1060.));
            const double Dapple=.54+.18*sin(.009*Q.X+.013*Q.Y)+.19*cos(Q.X*.013-.006*Q.Y)+.09*sin(Q.Y*.019);
            Col Tone=Mix(C(0x659D58),C(0xAED570),float(Dapple*.67));
            Tone=Mix(Tone,C(0x397E66),float(.23*Dapple+.52*Wood+.38*(1.-Ramp(108.,265.,CreekDist))));
            const double Path=RoadGap(Q);
            Tone=Mix(Tone,C(0xB89E58),float(.65*(1.-Ramp(85.,121.,Path))));
            double ShadeAt=0.;
            for(const auto& Patch:Stamps){
                const double D=(Patch.Center-Q).SizeSquared();
                if(D>=Patch.Radius*Patch.Radius)continue;
                const double Weight=1.-D/(Patch.Radius*Patch.Radius);
                ShadeAt+=Weight*Weight*Patch.Weight;
            }
            const double Sites=TowerGap(Q);
            const double Root=FMath::Min(.78,ShadeAt+.73*(1.-Ramp(101.,154.,Sites)));
            if(Board.Twin()){
                Tone=Mix(C(0xA4C8E0),C(0xF1F5F4),float(Dapple));
                Tone=Mix(Tone,C(0x6599B7),float(.43*Wood+.33*(1.-Ramp(108.,246.,CreekDist))));
                Tone=Mix(Tone,C(0x718597),float(.71*(1.-Ramp(84.,124.,Path))));
                Tone=Mix(Tone,C(0x234865),float(Root));
            }else Tone=Mix(Tone,C(0x123E39),float(Root));
            Field.Add({At(Q,Hill),Tone});
            if(x>-Xn&&y>-Yn){
                int Index=Field.Num()-1;
                auto& A=Field[Index-Width-1];auto& B=Field[Index-Width];auto& D=Field[Index];auto& E=Field[Index-1];
                M.FadeQuad(A.Pt,B.Pt,D.Pt,E.Pt,A.Hue,B.Hue,D.Hue,E.Hue);
            }
        }
    }

    void Landscape::MountainPath(int Entry)
    {
        FinishScope Surface(M,Coat::Clay);
        FRandomStream Dice(3842+Entry);
        const double End=Board.SectionLength(Entry);
        auto AtDist=[&](double D){
            if(D<0)return Board.Locate(0,Entry)+Board.PathDirection(0,Entry)*D;
            if(D>End)return Board.Locate(End,Entry)+Board.PathDirection(End-1.,Entry)*(D-End);
            return Board.Locate(D,Entry);
        };
        // Smooth the visible bevel along the lane. The gameplay spline stays unchanged.
        auto Along=[&](double D,double Across,double Height){
            const P Point=(AtDist(D-47)+AtDist(D+47)+AtDist(D)*2.)*.25;
            const P F=(AtDist(D+88)-AtDist(D-88)).GetSafeNormal();
            return At(Point+P(-F.Y,F.X)*Across,Height+.46*Entry);
        };
        auto Lip=[](double D,int S){return 90.+3.4*sin(.022*D+S)+1.9*cos(.071*D-.7*S);};
        const Col Brick=Board.Twin()?C(0x726761):C(0xA7774C);
        const Col Worn=Board.Twin()?C(0xA58768):C(0xCAA06B),Outer=Board.Twin()?C(0x7C9099):C(0x98734A);
        for(double d=-95.;d<End+40.;d+=15.){
            const double Next=d+15.;
            M.Quad(Along(d,-72,-1.25),Along(Next,-72,-1.25),Along(Next,72,-1.25),Along(d,72,-1.25),Worn);
            for(int s:{-1,1}){
                const double A=s==1?d:Next,B=s==1?Next:d;
                const double L=Lip(A,s),RR=Lip(B,s);
                M.FadeQuad(Along(A,71*s,-1.25),Along(B,71*s,-1.25),Along(B,RR*s,-2.1),Along(A,L*s,-2.1),Worn,Worn,Brick,Brick);
                M.FadeQuad(Along(A,L*s,-2.1),Along(B,RR*s,-2.1),Along(B,(RR+8.)*s,-6.5),Along(A,(L+8.)*s,-6.5),Brick,Brick,Outer,Outer);
            }
        }
        M.FinishKind=Coat::Road;
        auto Slab=[&](double A,double B,double L,double H,Col Tone,double Z){
            const double Cut=Dice.FRandRange(2.1f,5.4f);
            const P Rims[]={{A+Cut,L},{B-Cut,L},{B,L+Cut},{B,H-Cut},
                            {B-Cut,H},{A+Cut,H},{A,H-Cut},{A,L+Cut}};
            V Center=Along((A+B)*.5,(L+H)*.5,Z+.35);
            V Top[8],Wall[8];
            for(int i=0;i<8;i++){
                const P Q=Rims[i]+P(Dice.FRandRange(-1.f,1.f),Dice.FRandRange(-.73f,.73f));
                Wall[i]=Along(Q.X,Q.Y,-1.72);
                Top[i]=FMath::Lerp(Along(Q.X,Q.Y,Z),Center,.068);
            }
            for(int j=0;j<8;j++){
                const int k=(j+1)%8;
                const Col Shade=Tone*float(j==0||j>5?1.04:.96);
                M.Gradient(Center,Top[j],Top[k],Tone*1.02f,Shade,Shade);
                M.Quad(Wall[j],Wall[k],Top[k],Top[j],Shade*.81f);
            }
        };
        for(int band=0;band<4;band++){
            const double Left=(band-2)*35.;
            for(double d=-98.+band*9.;d<End+20.;){
                const double Length=Dice.FRandRange(35.f,73.f);
                const double F=Dice.FRand();
                const bool Side=band==0||band==3;
                if((d>499||d+Length<160)&&F>(Side?.16:.026)){
                    const float Tone=float(.18+.59*Dice.FRand());
                    const Col Slate=Board.Twin()?Mix(C(0xB1876B),C(0xE3C69E),Tone):Mix(C(0xD6AD7A),C(0xF4D296),Tone);
                    Slab(d,d+Length-1.1,Left+.7,Left+34.4,Side?Mix(Slate,Brick,.13f):Slate,.10+F*.67);
                }
                d+=Length;
            }
        }
        for(int s:{-1,1}){
            for(double d=-81.;d<End-14.;){
                const double Size=Dice.FRandRange(20.f,38.f);
                if((d>489.||d<153.)&&Dice.FRand()>.13){
                    const double Q=s*81.;
                    Slab(d,d+Size-2.6,Q-6.8,Q+6.8,Mix(Board.Twin()?C(0x525063):C(0x94644A),Board.Twin()?C(0xBFA184):C(0xDEAE78),Dice.FRandRange(.18f,.81f)),Dice.FRandRange(.1f,2.f));
                }
                d+=Size;
            }
        }
        for(double d=109;d<End-196;d+=518){
            V O=Along(d,0,2.25);
            V F=At(Board.PathDirection(d,Entry)),Side=Up3^F;
            for(int k:{-1,1}){
                Art.Light.Bar(O-F*11+Side*18*k,O+F*11,4.1,C(0xFFF0BB),.49);
            }
        }
    }
}
