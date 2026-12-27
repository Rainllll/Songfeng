#pragma once
#include "UI/Panels.h"

namespace Pine::UI
{
    // Scalable miniature portraits. The roofs, artillery bands and crystal
    // facets repeat the visual cues of the tower models on the road.
    inline void Portrait(Pen& D,P O,int Kind,double R)
    {
        auto Q=[&](double X,double Y){return O+P(X,Y)*R;};
        auto Bar=[&](double X,double Y,double X1,double Y1,double W,Col A){
            D.Stroke(Q(X,Y),Q(X1,Y1),W*R,A);
        };
        auto Quad=[&](double X,double Y,double W,double H,Col A){
            D.Box(O.X+R*X,O.Y+R*Y,W*R,H*R,A);
        };
        Col Hue=C(Hues[Kind]),Edge=C(0x754A2A),Ridge=C(0xFFE19A);
        Col Body=Kind==0?C(0xAE3B26):Kind==1?C(0x314F79):C(0x1C8296);
        Col Side=Kind==0?C(0x522828):Kind==1?C(0x1A2948):C(0x11465B);
        if(Kind==LightningTower){Body=C(0x7D49AC);Side=C(0x38274F);}
        if(Kind==BladeTower){Body=C(0x28986D);Side=C(0x144A47);}
        D.Dot(Q(0,.07),R*.96,Alpha(Dark,.8f),12);
        D.Dot(O,R*.95,Mix(Dark,Hue,.15f),12);
        D.Dot(O,R*.90,Mix(Dark,Hue,.045f),12);
        D.Polygon({Q(-.79,.57),Q(.79,.57),Q(.62,.83),Q(0,.97),Q(-.62,.83)},C(0x0B1B28));
        D.Polygon({Q(-.74,.52),Q(-.40,.23),Q(.44,.23),Q(.74,.52),Q(.52,.72),Q(0,.84),Q(-.52,.72)},C(0xA28662));
        D.Polygon({Q(-.64,.47),Q(0,.55),Q(0,.79),Q(-.55,.63)},Side);
        D.Polygon({Q(0,.55),Q(.62,.47),Q(.52,.63),Q(0,.79)},Body);
        D.Polygon({Q(-.48,-.1),Q(.49,-.1),Q(.57,.52),Q(0,.66),Q(-.58,.52)},Side);
        D.Polygon({Q(-.26,-.20),Q(.26,-.20),Q(.32,.55),Q(0,.66),Q(-.32,.55)},Body);
        for(double Sign:{-1.,1.}){
            Bar(Sign*.35,.08,Sign*.44,.52,.067,Ridge);
            Bar(Sign*.54,.5,0,.66,.058,Gold);
        }
        Quad(-.10,.2,.20,.32,Dark);
        Quad(-.055,.28,.11,.21,Ridge);
        if(Kind==0){
            D.Polygon({Q(-.76,.05),Q(-.42,-.21),Q(0,-.46),Q(.39,-.23),Q(.78,.05),Q(0,.21)},Body);
            for(double Sign:{-1.,1.}){
                Bar(0,.19,Sign*.78,.03,.072,Ridge);
                Bar(Sign*.78,.03,Sign*.83,-.07,.068,Gold);
                Bar(Sign*.21,.11,Sign*.09,-.26,.047,Edge);
                Bar(Sign*.68,-.80,Sign*.44,-.58,.095,C(0xE88C3B));
                Bar(Sign*.44,-.58,0,-.48,.117,Ridge);
                Bar(Sign*.67,-.80,0,-.16,.04,Ivory);
            }
            Bar(0,-.1,0,-.82,.117,Side);Bar(0,-.12,0,-.85,.062,Gold);
            D.Polygon({Q(0,-1.05),Q(.14,-.75),Q(-.14,-.75)},Ivory);
            D.Dot(Q(0,-.49),R*.115,C(0xB94926),8);D.Dot(Q(0,-.49),R*.06,Ridge,8);
        }else if(Kind==1){
            D.Polygon({Q(-.67,-.12),Q(0,-.34),Q(.66,-.12),Q(.64,.12),Q(0,.21),Q(-.64,.12)},C(0xB97937));
            Bar(-.59,.11,0,.20,.073,Ridge);Bar(0,.20,.59,.11,.073,Ridge);
            P Axis=Ray(-.64),Tangent{-Axis.Y,Axis.X};
            auto Tube=[&](double X,double Y){return Q(-.32,-.08)+(Axis*X+Tangent*Y)*R;};
            D.Dot(Q(-.32,-.08),R*.33,Side,14);
            D.Stroke(Tube(0,0),Tube(1,0),.66*R,C(0x101E35));
            D.Stroke(Tube(0,-.05),Tube(1,-.05),.48*R,C(0x344970));
            D.Stroke(Tube(.05,-.2),Tube(.94,-.2),.095*R,C(0x89ACCF));
            for(double I:{.18,.78})D.Stroke(Tube(I,-.34),Tube(I,.34),.105*R,Gold);
            D.Dot(Tube(1,0),.36*R,Edge,12);D.Dot(Tube(1,-.03),.34*R,Ridge,12);
            D.Dot(Tube(1.03,-.04),.24*R,C(0x192239),12);
            D.Dot(Tube(1.05,-.06),.16*R,Dark,12);
            D.Dot(Q(-.36,-.03),R*.19,Hue,10);D.Dot(Q(-.36,-.03),R*.10,Side,8);
        }else if(Kind==LightningTower){
            D.Dot(Q(0,-.35),R*.66,Mix(Dark,Hue,.20f),12);
            D.Dot(Q(0,-.36),R*.47,Mix(Dark,Hue,.39f),12);
            for(double Sign:{-1.,1.}){
                Bar(Sign*.36,.13,Sign*.72,-.18,.13,Ridge);
                Bar(Sign*.72,-.18,Sign*.58,-.63,.089,Gold);
                for(int J=0;J<3;++J)Bar(Sign*(.54-J*.03),-.25-.12*J,Sign*(.8-J*.03),-.32-.12*J,.075,J==1?Ridge:Hue);
                D.Dot(Q(Sign*.56,-.66),R*.096,Ivory,7);
            }
            Emblem(D,Q(0,-.38),Kind,.64*R);
        }else if(Kind==BladeTower){
            D.Dot(Q(0,-.27),R*.74,Side,12);
            D.Dot(Q(0,-.27),R*.57,Ridge,14);
            D.Dot(Q(0,-.27),R*.48,Dark,12);
            Emblem(D,Q(0,-.27),Kind,.87*R);
        }else{
            D.Dot(Q(0,-.35),.56*R,Alpha(Blue,.2f),14);
            for(double Sign:{-1.,1.}){
                Bar(Sign*.3,.1,Sign*.65,-.2,.12,C(0x338FA4));
                Bar(Sign*.65,-.18,Sign*.56,-.55,.08,Ridge);
                D.Shard(Q(Sign*.61,-.57),R*.135,Ivory,Blue);
            }
            D.Shard(Q(0,-.41),R*.70,C(0xCAFDF9),C(0x2CCAF4));
            D.Shard(Q(-.06,-.48),R*.45,C(0x78DEF8),C(0x238BC4));
            Bar(0,-1.05,-.39,-.45,.046,Paper);
            D.Polygon({Q(-.62,-.03),Q(0,.13),Q(.62,-.03),Q(.46,.18),Q(0,.26),Q(-.46,.18)},C(0x376390));
            Bar(-.61,-.04,0,.12,.076,Ridge);Bar(.61,-.04,0,.12,.076,Ridge);
        }
    }
    inline void TroopBadge(Pen& D,int Kind,P O,double R,Col Hue)
    {
        auto Q=[&](double X,double Y){return O+P(X,Y)*R;};
        Col Edge=Mix(Hue,Dark,.61f);
        D.Dot(O,R,Dark,10);
        D.Polygon({Q(-.60,.04),Q(.60,.04),Q(.49,.56),Q(0,.79),Q(-.49,.56)},Edge);
        D.Polygon({Q(-.51,.03),Q(.51,.03),Q(.33,.34),Q(0,.46),Q(-.33,.34)},Ink);
        for(double J:{-1.,1.}){
            D.Stroke(Q(.10*J,.26),Q(.37*J,.18),.088*R,Ivory);
            if(Kind==3)D.Polygon({Q(.38*J,-.39),Q(.89*J,-.70),Q(.67*J,-.13),Q(.42*J,.06)},Gold);
        }
        if(Kind==0)D.Dot(Q(0,-.65),R*.2,Lacquer,8);
        if(Kind==1)D.Polygon({Q(0,-.40),Q(.81,-.84),Q(.50,-.38)},Hue);
        D.Polygon({Q(-.73,.04),Q(-.43,-.44),Q(0,-.63),Q(.43,-.44),Q(.73,.04)},Hue);
        D.Stroke(Q(-.73,.04),Q(.73,.04),R*.104,Edge);
        if(Kind>1)D.Stroke(Q(0,-.48),Q(0,.58),R*.17,Hue);
        else D.Dot(Q(0,-.27),R*.105,Dark,4);
    }
    enum class Glyph { Play, Pause, Next, Undo, Redo, Book, Sound, Mute, Settings, Menu, Close, Exit, Mark, Coins, Aim, Zoom, Map };
    inline void Icon(Pen& D,Glyph G,P O,double R,Col Tint)
    {
        auto Q=[&](double X,double Y){return O+P(X,Y)*R;};
        auto LineTo=[&](double X,double Y,double A,double B,double Thick=.15){
            D.Stroke(Q(X,Y),Q(A,B),Thick*R,Tint);
        };
        switch(G){
        case Glyph::Play:D.Polygon({Q(-.56,-.83),Q(.83,0),Q(-.56,.83)},Tint);break;
        case Glyph::Pause:for(double I:{-.39,.39})LineTo(I,-.76,I,.76,.38);break;
        case Glyph::Next:
            for(double I:{-.54,.09}){LineTo(I,-.62,I+.61,0,.2);LineTo(I+.61,0,I,.62,.2);}break;
        case Glyph::Undo:case Glyph::Redo:{
            double S=G==Glyph::Undo?1.:-1.;
            D.Polygon({Q(-.99*S,-.34),Q(-.27*S,-.98),Q(-.27*S,.31)},Tint);
            LineTo(-.38*S,-.34,.27*S,-.34,.24);
            LineTo(.23*S,-.34,.69*S,.02,.24);LineTo(.68*S,-.03,.69*S,.48,.24);
            LineTo(.72*S,.4,.35*S,.76,.24);LineTo(.41*S,.74,-.47*S,.74,.24);
            break;}
        case Glyph::Book:
            for(double S:{-1.,1.}){
                LineTo(.04*S,-.54,.88*S,-.8);LineTo(.88*S,-.84,.88*S,.5);
                LineTo(.94*S,.46,.03*S,.76);LineTo(.07*S,.76,.07*S,-.58);
                LineTo(.29*S,-.13,.64*S,-.25,.10);LineTo(.29*S,.17,.64*S,.05,.10);
            }break;
        case Glyph::Sound:case Glyph::Mute:
            D.Polygon({Q(-.97,-.32),Q(-.48,-.32),Q(-.48,.32),Q(-.97,.32)},Tint);
            D.Polygon({Q(-.55,-.32),Q(.02,-.81),Q(.02,.81),Q(-.55,.32)},Tint);
            if(G==Glyph::Mute){LineTo(.34,-.29,.91,.29);LineTo(.91,-.29,.34,.29);}
            else for(double S:{1.,-1.}){LineTo(.29,.35*S,.48,0);LineTo(.56,.67*S,.89,0);}
            break;
        case Glyph::Settings:
            for(int I=0;I<3;I++){
                const double Y=(I-1)*.62,X=I==1?.36:-.3;
                LineTo(-.94,Y,.94,Y,.12);D.Dot(Q(X,Y),R*.245,Tint,9);
            }break;
        case Glyph::Map:
            for(int I=0;I<3;I++){
                const double X=-.94+I*.63,Y=I==1?-.86:-.58,H=I==1?-.58:-.86;
                LineTo(X,Y,X+.63,H,.14);LineTo(X,Y+1.42,X+.63,H+1.42,.14);
                LineTo(X,Y-.05,X,Y+1.47,.14);
            }
            LineTo(.95,-.91,.95,.61,.14);break;
        case Glyph::Menu:for(int I=-1;I<=1;I++)LineTo(-.87,I*.61,.87,I*.61,.19);break;
        case Glyph::Close:LineTo(-.61,-.61,.61,.61,.2);LineTo(.61,-.61,-.61,.61,.2);break;
        case Glyph::Exit:
            LineTo(-.74,-.80,-.74,.80);LineTo(-.81,-.78,.18,-.78);LineTo(-.81,.78,.18,.78);
            LineTo(-.35,0,.82,0);LineTo(.38,-.49,.91,.05);LineTo(.91,-.05,.38,.49);break;
        case Glyph::Mark:LineTo(-.82,0,-.26,.56,.24);LineTo(-.34,.56,.85,-.64,.24);break;
        case Glyph::Zoom:
            for(double X:{-1.,1.})for(double Y:{-1.,1.}){
                LineTo(X*.8,Y*.3,X*.8,Y*.86);LineTo(X*.8,Y*.8,X*.29,Y*.8);
            }break;
        case Glyph::Aim:
            D.Dot(O,R*.29,Tint,8);for(int I=0;I<4;I++)D.Stroke(O+Ray(I*Tau/4.)*R*.52,O+Ray(I*Tau/4.)*R,.19*R,Tint);break;
        default:Coin(D,O,R);break;
        }
    }
    inline void IconButton(Pen& D,Box2 A,int Id,Glyph G,const FString& Label,bool Primary=false,int Size=20){
        double Y=A.Center().Y+D.Control(A,Id,Primary);
        Col Dye=Primary?Dark:D.Over(Id)?Gold:Ivory;
        double Half=(Label.Len()*Size+38.)*.5;
        Icon(D,G,P(A.Center().X-Half+13,Y),13,Primary?Dark:Gold);
        D.Text(Label,A.Center().X+18,Y,Size,Dye);
    }
    inline void ToggleButton(Pen& D,Box2 Rect,int Id,const FString& Text,bool Enabled)
    {
        double H=D.Control(Rect,Id,false,true,Enabled?Mint:Gold,Enabled);
        double Y=Rect.Center().Y+H;
        D.Text(Text,Rect.Center().X-24,Y,18,Enabled?Ivory:Sub);
        P A(Rect.X+Rect.W-36,Y);
        D.Box(A.X-19,A.Y-10,38,20,Enabled?C(0x27987E):C(0x526465),10);
        D.Dot(A+P(Enabled?9.:-9.,0),7.6,Enabled?Ivory:C(0xB6C4B8),14);
    }
}
