#include "Scene/Landscape.h"
#include "Core/Grove.h"

namespace Pine::Garden
{
    void Landscape::Stone(V O,double W,double H,double Angle,Col Base)
    {
        FinishScope Surface(M,Coat::Stone);
        constexpr int N=7;
        V Rim[N],Bottom[N],Top[N];
        const V Shift=Dir(Angle*.73)*W*.169;
        const double Aspect=R(.65,.95);
        const Col Lower=Mix(Base,C(0x152738),.49f);
        const Col Cap=Board.Twin()?Mix(Base,C(0xE8F2FE),W>26?.89f:.36f):Mix(Base,C(0xDDC4A0),.22f);
        for(int i=0;i<N;i++){
            const double U=Tau*i/N;
            V F=(Dir(Angle)*cos(U)+Dir(Angle+Tau*.25)*sin(U)*Aspect)*W*R(.85,1.08);
            Bottom[i]=O+F-Up3*(W*.16);
            Rim[i]=O+F*R(.86,1.03)+Up3*H*R(.40,.78);
            Top[i]=O+F*R(.41,.79)+Shift+Up3*H*R(.85,1.03);
        }
        for(int i=0;i<N;i++){
            int k=(i+1)%N;
            const Col Bright=Base*float(R(.82,1.11));
            M.FadeQuad(Bottom[i],Bottom[k],Rim[k],Rim[i],Lower,Lower,Bright,Bright);
            M.FadeQuad(Rim[i],Rim[k],Top[k],Top[i],Bright,Bright,Cap,Cap);
            M.Gradient(Top[i],Top[k],O+Up3*H+Shift,Cap,Cap,Cap*1.05f);
        }
        if(W>18)Shadow(Flat(O),W*1.74,.74);
    }

    namespace
    {
        void Bush(Mesh& M,V O,double S,Col Tone)
        {
            FinishScope Surface(M,Coat::Leaf);
            const double A=O.X*.067;
            for(int i=0;i<4;i++){
                const V F=Dir(A+2.43*i);
                const V Q=O+F*(S*.45)+Up3*S*(.29+.126*i);
                const Col Shade=Tone*float(.7+.12*i);
                const int Start=M.Vertices.Num();
                M.Ellipsoid(Q,V(.71,.65,.61)*S,Shade,6,3,A);
                for(int j=Start;j<M.Vertices.Num();j++){
                    const V D=M.Vertices[j]-Q;
                    M.N[j]=(M.N[j]*.33+D.GetSafeNormal()*.67).GetSafeNormal();
                }
                const V K=Q+Up3*S*.57;
                for(int k=0;k<5;k++){
                    const V D=Dir(k*2.4+i),Side=Up3^D;
                    const V Tip0=K+D*S*.61+Up3*S*.19*cos(4.*k+i);
                    M.Gradient(K-Side*S*.18,Tip0,K+Side*S*.18,Shade,Shade*1.52f,Shade);
                }
            }
        }
        void Flowers(Mesh& M,V O,double S,bool Warm)
        {
            FinishScope Surface(M,Coat::Leaf);
            const Col Color=Warm?C(0xFF7131):C(0xFFF2BE);
            for(int i=0;i<4;i++){
                V F=Dir(2.4*i);
                V Stem=O+F*(i*5.+2.)*S;
                V Head=Stem+F*6*S+Up3*(14+4*i)*S;
                M.Bar(Stem,Head,1.1*S,C(0x608336));
                for(int k=0;k<5;k++){
                    V Side=Dir(Tau*k/5.);
                    V Q=Head+(Side*6.+Up3*2.8)*S;
                    V W=(Up3^Side)*3.42*S;
                    M.Tri(Head,Q-W,Q+W,Color);
                }
                M.Cylinder(Head,2.4*S,3.7*S,C(0xFFC136),5);
            }
        }
    }
    void Landscape::Vegetation()
    {
        const Col Leaf=C(0x3F833E),Forest=C(0x105055);
        const Col Granite=C(0x68747B),Dark=C(0x344259);
        // Framing crags, with irregular caps and split faces.
        for(int j=0;j<69;j++){
            const double Angle=j*2.399;
            P Q(cos(Angle)*R(2050,2610),sin(Angle)*R(1260,1940));
            if(FMath::Abs(Q.X-Creek(Q.Y))<205.||RoadGap(Q)<360.||(Q-Board.Road.Last()).Size()<586.)continue;
            double High=R(131,490);
            if(Q.Y>0)High*=.59;
            Stone(At(Q,-29.),R(110,247),High,Angle,Mix(Dark,Granite,float(R(.21,.97))));
        }
        // Offset rows of cedar, maple and ginkgo. Interior clearings are kept open.
        for(int y=-13;y<=11;y++)for(int x=-17;x<=17;x++){
            P Q(x*126.+R(-49,49),y*124.+R(-49,49));
            const double Bound=FMath::Max(FMath::Abs(Q.X)/1620.,FMath::Abs(Q.Y)/985.);
            const double Path=RoadGap(Q),Tower=TowerGap(Q);
            const double River=FMath::Abs(Q.X-Creek(Q.Y));
            if(Path<197.||River<147.||Tower<216.||(Q-Board.Road.Last()).Size()<355.||(Q-P(-1317,55)).Size()<212.)continue;
            if(Q.Y>0 && Path<255)continue;
            if(Bound<.82&&(R(0,1)>.24||Path<215.||Tower<243.))continue;
            if(Bound>.83&&Bound<.97&&R(0,1)>.80)continue;
            const bool Tall=Bound>.86;
            double Height=R(186,374)*(Tall?FMath::Clamp(Bound,.76,1.24):.47);
            if(Q.Y>695)Height*=.8;
            const V Root=At(Q,Rise(Q)-3.);
            double Nut=.56+.17*cos(Q.X*.009+Q.Y*.008)+.13*sin(Q.X*.004);
            if(R(0,1)<Nut){
                Col Pigment=Mix(Forest,C(0x579443),float(R(.05,.74)));
                Grove::PineTree(M,Root,Height,Pigment);
            }else{
                const Col Dye=Mix(C(0xC93520),C(0xFFC331),float(R(.015,.995)));
                Grove::Oak(M,Root,Height*.79,Dye);
            }
            Shadow(Q,Height*.62,.88);
        }
        // Crescent clusters along banks, bends and the edges of the forest.
        for(int j=0;j<1490;j++){
            P Q(R(-1890,1830),R(-1110,1070));
            const double Water=FMath::Abs(Q.X-Creek(Q.Y));
            const double Gap=RoadGap(Q);
            if(Water<108||Gap<111||TowerGap(Q)<136||(Q-Board.Road.Last()).Size()<319||(Q-P(-1317,55)).Size()<142)continue;
            const V O=At(Q,Rise(Q));
            const double Seed=R(0.,Tau);
            const double Patch=sin(.023*Q.X+sin(.018*Q.Y))+sin(Q.Y*.033);
            const double Pick=R(0,1);
            if(Pick<.113 && Gap>138){
                const double Size=FMath::Min(R(22.,57.),FMath::Min(Gap-94,TowerGap(Q)-92));
                const Col Pigment=Mix(Granite,Dark,float(R(.14,.88)));
                Stone(O,Size,Size*R(.53,.93),Seed,Pigment);
                Stone(O+Dir(Seed+1.3)*Size*.94,Size*.41,Size*.27,Seed+.8,Pigment);
                Grove::Tuft(M,O-Dir(Seed)*Size,R(.88,1.6),Leaf);
            }else if(Pick<.289&&Gap>142.){
                double Size=R(17,41);
                const Col Tint=Mix(C(0x196653),C(0x93AE38),float(R(.04,.76)));
                Bush(M,O,Size,Tint);
                Shadow(Q,Size*2.27,.86);
                if(Patch>.44)Flowers(M,O+Dir(Seed)*Size,R(.66,1.1),j%3==0);
            }else if(Pick<.346&&Patch>-.34){
                Flowers(M,O,R(.65,1.23),j%3==0);
                Grove::Tuft(M,O,1.,Leaf);
            }else {
                const Col Tint=Mix(Leaf,C(0xCDD958),float(R(.18,.82)));
                const double Size=R(.47,1.14);
                Grove::Tuft(M,O,Size,Tint);
                if(Patch>-.33)for(int k=0;k<3;k++)Grove::Tuft(M,O+Dir(Seed+2.4*k)*R(11.,29.),Size*R(.56,.94),Tint);
            }
        }
        M.FinishKind=Coat::Leaf;
        for(int j=0;j<1820;j++){
            const P Q(R(-1660,1530),R(-985,951));
            if(FMath::Abs(Q.X-Creek(Q.Y))<107||TowerGap(Q)<126||RoadGap(Q)<97||(Q-Board.Road.Last()).Size()<318)continue;
            const double Seed=R(0.,Tau);
            V O=At(Q,Rise(Q)+.98),F=Dir(Seed)*R(3.,9.),Side=Up3^F;
            const Col Gold=Mix(C(0xD67E36),C(0xF7CB46),float(R(.1,1.)));
            M.Gradient(O-F,O-Side*.62+Up3*1.1,O+F+Up3*.84,Gold*.63f,Gold,Gold);
            M.Gradient(O-F,O+F+Up3*.84,O+Side*.62+Up3*1.3,Gold,Gold*.86f,Gold);
        }
        M.FinishKind=Coat::Plain;
    }
}
