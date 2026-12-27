#include "UI/Symbols.h"

namespace Pine
{
    void Pass::MapUI(Pen& D,bool Numbers)const
    {
        using namespace UI;
        if(Twin()&&!Fighting&&!Casting&&!Compare&&SiteMenu<0&&Selected<0&&End==Playing){
            const auto& Wave=Waves[CurrentWave()];
            for(int Entry=0;Entry<2;++Entry){
                const P Q=D.Project(At(Locate(305.,Entry),28.))+P(0,-77.);
                if(Q.X<69||Q.X>D.W-69||Q.Y<113||Q.Y>D.H-165)continue;
                const Col Hue=C(RouteColors[Entry]);
                D.Face({Q.X-59,Q.Y-18,118,36},C(0x193F40),Ink,Hue,9,1.5);
                D.Polygon({Q+P(-7,18),Q+P(7,18),Q+P(0,25)},Hue);
                D.Text(Bridges[Entry],Q.X-27,Q.Y,17,Hue);
                D.Text(TEXT("× ")+N(Wave.Arrivals[Entry]),Q.X+23,Q.Y,18,Ivory);
            }
        }
        for(int i=0;i<Towers.Num();i++){
            const Tower& A=Towers[i];
            P Foot=D.Project(At(Sites[i],23));
            P Head=D.Project(At(Sites[i],A.Kind<0?25:TowerHeight(A.Kind)));
            double Width=(D.Project(At(Sites[i]+P(89,0),23))-Foot).Size();
            if(!Casting)D.ZoneAt({Foot.X-Width,Head.Y-27,2*Width,Foot.Y-Head.Y+41},Action::Site+i);
            if(Compare&&!Casting){
                P Q=Foot+P(0,A.Kind>=0?29:0);
                FString Label0=A.Kind>=0?TEXT("总伤 ")+N(FMath::RoundToInt(A.Dealt)):
                    FString::Printf(TEXT("%.1f 米"),LengthInRange(Sites[i],Types[Shop].Radius));
                double Width0=A.Kind>=0?122.:92.;
                Col Tint=C(Hues[A.Kind>=0?A.Kind:Shop]);
                D.Box(Q.X-Width0*.5,Q.Y-16,Width0,32,Wash,10);
                D.Text(Label0,Q.X,Q.Y,17,Tint);
                if(A.Kind==2&&Fighting){
                    D.Box(Q.X-61,Q.Y+13,122,28,Wash,7);
                    D.Text(TEXT("本波助碎冰 ")+N(A.Wave.Assists),Q.X,Q.Y+26,15,Blue);
                }
            }else if(A.Kind>=0){
                if(!Casting)LevelBadge(D,i,Foot);
            }
        }
        // Reserve a clear patch for the large model. Its health is already shown
        // in the pinned status bar. Route smaller health bars around it.
        const Mob* Large=Boss();
        P Center0=Large?D.Project(At(Large->Pos,168)):P(-990,-990);
        double Half=Large?(D.Project(At(Large->Pos+P(130,0),168))-Center0).Size():0;
        TArray<Box2,TInlineAllocator<32>> Used;
        if(Large)Used.Add({Center0.X-Half,Center0.Y-Half,Half*2,Half*1.8});
        int ChainIds[ChainLimit],Count=0;
        if(TracingShot()&&Towers[Selected].Kind==LightningTower){
            const int Target=TargetFor(Selected);
            if(Target>=0)Count=ChainPath(Selected,Target,ChainIds);
        }
        auto Badge=[&](P Q,int Order){
            D.Dot(Q,12,Dark,16);
            D.Dot(Q,10,Order==1?C(0x9654D1):C(0x603A90),16);
            D.Text(N(Order),Q.X,Q.Y,15,Ivory);
        };
        for(const auto& A:Army){
            if(A.HP<=0)continue;
            int Order=0;
            for(int i=0;i<Count;i++)if(&Army[ChainIds[i]]==&A)Order=i+1;
            if(A.Kind==3){
                if(Order)Badge(Center0-P(0,Half*.6),Order);
                continue;
            }
            double Width=A.Kind==2?44:32;
            P Anchor=D.Project(At(A.Pos,UnitHeight(A.Kind)+10));
            if(A.Pos.X<-1000&&FMath::Abs(A.Pos.Y-BridgeY(A.Entry))<108.)Anchor.Y-=5;
            const double Extra=Order?26.:0.,HalfH=Order?12.:7.;
            auto Overlaps=[&](P Point){
                for(const auto& R:Used)if(Point.X>R.X-Width*.5-4 && Point.X<R.X+R.W+Width*.5+Extra+4
                    && Point.Y>R.Y-HalfH-1 && Point.Y<R.Y+R.H+HalfH+1)return true;
                return false;
            };
            P Q=Anchor;
            if(Overlaps(Q)){
                double Side=Q.X<Center0.X?-1.:1.;
                for(int j=1;j<=9;j++){
                    double Shift=j*16.;
                    P Offsets[]={P(0,-Shift),P(Side*Shift,0),P(-Side*Shift,0),P(Side*Shift,-Shift),P(-Side*Shift,-Shift)};
                    bool Found=false;
                    for(P Offset:Offsets)if(!Overlaps(Anchor+Offset)){
                        Q=Anchor+Offset;Found=true;break;
                    }
                    if(Found)break;
                }
                if((Q-Anchor).Size()>17.)D.Stroke(Anchor+P(0,4),Q,1.8,Alpha(Dark,.65f));
            }
            Used.Add({Q.X-Width*.5-Extra-1,Q.Y-HalfH,Width+Extra+2,HalfH*2.});
            if(Order)Badge(Q-P(Width*.5+14,0),Order);
            Col Tint=A.Angry?Coral:A.Slow>0?Blue:C(Uniforms[A.Kind]);
            D.Box(Q.X-Width*.5-2,Q.Y-6,Width+4,11,Alpha(Dark,.95f),5);
            D.Progress({Q.X-Width*.5,Q.Y-4,Width,7},A.HP/A.MaxHP,A.Hurt>.06?Ivory:Tint);
            if(A.Slow>0){
                D.Progress({Q.X-Width*.5,Q.Y+5,Width,3},A.Slow/Chill,Blue,Dark);
                if(A.Mark>0)D.Dot(Q+P(Width*.5+6,0),5,Mint,4);
            }
            if(A.Stun>0)Star(D,Q-P(0,13),8,Gold);
        }
        if(Numbers)for(const auto& A:Words){
            double U=A.Age/A.Life;
            P O=D.Project(At(A.Point,A.Height))-P(0,16+36*U);
            if(Large&&FMath::Abs(O.X-Center0.X)<Half+54.&&FMath::Abs(O.Y-Center0.Y)<Half+10.){
                const double Side=O.X>Center0.X?1.:-1.;
                O.X=Center0.X+Side*(Half+41.);
                O.Y=FMath::Min(O.Y,Center0.Y-Half*.55);
            }
            if(O.Y<116.)O.Y=116.;
            const double HalfText=FMath::Max(21.,A.Label.Len()*A.Size*.44);
            for(int count=0;count<4;count++){
                bool Found=false;
                for(const auto& R:Used)if(O.X>R.X-HalfText&&O.X<R.X+R.W+HalfText&&O.Y>R.Y-12&&O.Y<R.Y+R.H+12){
                    Found=true;O.Y=R.Y-14;break;
                }
                if(!Found||O.Y<125.)break;
            }
            Used.Add({O.X-HalfText,O.Y-10,HalfText*2.,20});
            float Opacity=FMath::Clamp((1.-U)*3.1,0.,1.);
            D.Text(A.Label,O.X+1,O.Y+2,A.Size,Alpha(Dark,Opacity));
            D.Text(A.Label,O.X,O.Y,A.Size,Alpha(A.Tint,Opacity));
        }
        if(Casting&&Ground.SizeSquared()<1.e7){
            AimReadout(D);
        }else if(Hover>=0&&Selected<0&&SiteMenu<0&&!Compare&&!Casting&&Towers.IsValidIndex(Hover)){
            const Tower& A=Towers[Hover];
            P Q=D.Project(At(Sites[Hover],16));
            double Top=D.Project(At(Sites[Hover],A.Kind>=0?TowerHeight(A.Kind)+19.:45.)).Y;
            double Y=Top<183?Q.Y+80.:Top-55.;
            Y=FMath::Clamp(Y,Large?189.:130.,D.H-213.);
            double X=FMath::Clamp(Q.X,160.,D.W-160.);
            D.Face({X-146,Y-23,292,46},Paint,Dark,Brass,10,1.4);
            if(A.Kind<0&&!Armed){
                D.Text(TEXT("＋   选择塔楼     ·     塔位 ")+N(Hover+1),X,Y,19,Gold);
            }else if(A.Kind<0){
                D.Text(Types[Shop].Name+TEXT("   ")+N(Price(Hover))+TEXT(" 金     覆盖 ")+FString::Printf(TEXT("%.1f 米"),LengthInRange(Sites[Hover],Reach(Hover))),
                    X,Y,18,Coins>=Price(Hover)?C(Hues[Shop]):Coral);
            }else{
                const UpgradeStep NextLevel=Offer(Hover);
                FString Info=Types[A.Kind].Name+TEXT("  ")+N(A.Rank)+TEXT(" 级  ·  ");
                if(!NextLevel.Level)Info+=TEXT("满级  ")+FString(Titles[A.Kind][A.Path-1]);
                else if(NextLevel.Missing)Info+=TEXT("升级差 ")+N(NextLevel.Missing)+TEXT(" 金");
                else Info+=TEXT("点塔升级  ")+N(NextLevel.Cost)+TEXT(" 金");
                D.Text(Info,X,Y,18,NextLevel.Missing?Coral:C(Hues[A.Kind]));
            }
        }
        if(T-GoalTime<.4){
            double Age=(T-GoalTime)/.4;
            for(int i=0;i<12;i++)D.Box(D.W-12.*i-12,0,12,D.H,Alpha(Coral,.43*(1.-i/12.)*(1.-Age)));
        }
    }
    void Pass::Hud(Pen& D,bool Numbers)const
    {
        using namespace UI;
        const double X=D.CX,L=X-780;
        // Keep the last impact in view. There is no new buying phase at the end.
        if(End!=Playing){
            const bool Won=End==Victory;
            const Col Accent=Won?Gold:Coral;
            D.Panel({X-199,26,398,59},Wash,14);
            Shield(D,P(X-162,55),19,Accent);
            D.Left(Won?FString(TEXT("守住"))+ChapterName():FString(TEXT("城门失守")),X-130,55,23,Accent);
            D.Box(X+18,41,1,29,Line);
            D.Text(TEXT("击败  ")+N(Kills),X+105,55,21,Ivory);
            ImpactReadout(D);
            return;
        }
        MapUI(D,Numbers);
        Picker(D);
        TowerWheel(D);
        const March& Wave=Waves[CurrentWave()];
        // Reserve the top edge for status. Keep the middle of the road clickable.
        Card(D,{L,16,311,74});
        Shield(D,{L+37,53},22,T-GoalTime<.55?Coral:C(0xFFA788));
        D.Left(TEXT("城防"),L+71,37,16,Sub,false);
        D.Left(N(Lives)+TEXT(" / ")+N(MaxLives),L+70,64,24,Lives<6?Coral:Ivory);
        D.Box(L+166,30,1,46,Line);
        Coin(D,{L+201,53},19);
        D.Left(TEXT("金币"),L+231,37,16,Sub,false);
        D.Left(N(Coins),L+230,64,26,Gold);

        Card(D,{X-392,16,690,74});
        double Flag=X-352;
        D.Polygon({{Flag-26,16},{Flag+26,16},{Flag+26,83},{Flag,96},{Flag-26,83}},C(0xD0A369));
        D.Polygon({{Flag-24,16},{Flag+24,16},{Flag+24,82},{Flag,93},{Flag-24,82}},Lacquer);
        D.Box(Flag-24,19,48,2,Alpha(Gold,.6f));
        D.Text(N(CurrentWave()+1),Flag,46,32,Ivory);
        D.Text(TEXT("波"),Flag,72,15,Gilt);
        D.Left(Wave.Title,X-304,38,23,Ivory);
        for(int k=0;k<Waves.Num();k++){
            double Left=X-304+k*21.;
            D.Box(Left,66,17,5,k<CurrentWave()?Mint:k==CurrentWave()?Gold:Faint,1.5);
        }
        int Done=FMath::Max(0,Spawned-Army.Num());
        const Col PhaseColor=Hold?Gold:Mint;
        if(Fighting){
            D.Left(Hold?TEXT("战术暂停"):TEXT("交战中"),X-168,39,17,PhaseColor);
            D.Left(TEXT("剩余  ")+N(Targets()-Done)+TEXT(" / ")+N(Targets()),X-168,67,17,Sub);
            const double LineY=Twin()?63.:50.;
            if(Twin()){
                for(int Entry=0;Entry<2;++Entry){
                    const int Left=Wave.Arrivals[Entry]-Notes.Stopped[Entry]-Notes.Breaches[Entry];
                    const Col Hue=C(RouteColors[Entry]);
                    const double AtX=X-20+Entry*148.;
                    Knot(D,{AtX+5,39},4.8,Left?Hue:Dim);
                    D.Left(FString(Bridges[Entry])+TEXT("   ")+N(Left)+TEXT(" / ")+N(Wave.Arrivals[Entry]),
                           AtX+20,39,17,Left?Hue:Dim);
                }
            }
            D.Progress({X-22,LineY,286,9},double(Done)/Targets(),PhaseColor);
            D.Dot({X-22+286.*Spawned/Targets(),LineY+4.5},6.,Gold,4);
        }else{
            EnemyRoster(D);
        }
        Card(D,{X+332,16,448,74});
        const int Ids[]={107,101,102};
        const TCHAR* Names[]={TEXT("对比"),TEXT("图鉴"),TEXT("菜单")};
        const TCHAR* Keys[]={TEXT("Tab"),TEXT("H"),TEXT("Esc")};
        for(int I=0;I<3;I++){
            Box2 A{X+342+145.*I,26,138,54};
            bool On=I==0&&Compare;
            double Y=A.Center().Y+D.Control(A,Ids[I],false,true,Mint,On);
            Key(D,{A.X+36,Y},Keys[I],I==1?27:41,On?Mint:Sub);
            D.Text(Names[I],A.X+94,Y,20,On?Mint:D.Over(Ids[I])?Gold:Ivory);
        }
        if(const Mob* GiantUnit=Boss()){
            const double Start=X-392;
            Card(D,{Start,103,520,44});
            double Rate=GiantUnit->HP/GiantUnit->MaxHP;
            D.Left(GiantUnit->Angry?TEXT("巨像 · 狂暴"):Twin()?TEXT("踏雪巨像"):TEXT("山岭巨像"),Start+24,125,19,GiantUnit->Angry?Coral:Gold);
            D.Progress({Start+145,119,236,12},Rate,GiantUnit->Angry?Coral:C(0xFFA056));
            D.Box(Start+145+236*RageThreshold,115,3,20,Ivory);
            if(GiantUnit->Slow>0){
                D.Progress({Start+145,134,236,3},GiantUnit->Slow/Chill,Blue,Ink);
                D.Dot({Start+133,125},5,Blue,4);
            }
            D.Text(N(FMath::CeilToInt(GiantUnit->HP))+TEXT(" / ")+N(FMath::RoundToInt(GiantUnit->MaxHP)),Start+449,125,17,Ivory);
        }
        const double HintY=D.H-147;
        int Id=D.HotId;
        bool ToolInfo=!Casting&&D.HotAge>=.18&&(ShopKind(Id)>=0||Id==26||Id==27);
        if(T<TipEnd)D.Banner(Tip,TipColor,HintY,595);
        else if(ToolInfo)Tooltip(D);
        else if(Casting)D.Banner(Hold?TEXT("暂停中    左键降下陨火    ·    右键取消"):TEXT("瞄准中    左键降下陨火    ·    右键取消"),Gold,HintY,456);
        else if(Compare)D.Banner(Types[Shop].Name+(Fighting?TEXT("覆盖路长   ·   总伤害与碎冰助攻   ·   Tab 收起"):TEXT("覆盖路长   ·   已建塔显示总伤害   ·   Tab 收起")),Gold,HintY,558);
        else if(SiteMenu>=0)D.Banner(TEXT("点塔楼或按数字 1 到 5 建造    ·    右键取消"),Ivory,HintY,464);
        else if(TracingShot()){
            const auto& A=Towers[Selected];
            const int Target=TargetFor(Selected);
            if(Target<0)D.Banner(TEXT("战术暂停    ·    射程内暂无目标"),Sub,HintY,355);
            else if(A.Kind==LightningTower){
                int ChainIds[ChainLimit];
                const int Hits=ChainPath(Selected,Target,ChainIds);
                D.Banner(TEXT("战术暂停    ·    当前可连击 ")+N(Hits)+TEXT(" 人    ·    数字显示传导顺序"),C(Hues[A.Kind]),HintY,535);
            }else D.Banner(TEXT("战术暂停    ·    青线为去程    ·    金线为回程"),Mint,HintY,566);
        }
        else if(Hold&&Selected<0)D.Banner(TEXT("战术暂停    仍可布防、升级和施放陨火"),Mint,HintY,458);
        else if(Armed&&Hover<0)D.Banner(Types[Shop].Name+TEXT("    ·    点击空位连续建造    ·    右键取消"),C(Hues[Shop]),HintY,470);
        else if(!Fighting){
            if(T-AfterWave<3.1&&Selected<0)
                D.Banner(OrderName(Round-1)+TEXT(" 守住了    击败 ")+N(LastKills)+TEXT("    城防 −")+N(LastWounds)+TEXT("    奖励 +")+N(LastBonus)+TEXT(" 金"),Gold,HintY,515);
            else if(Selected<0&&Hover<0){
                if(Round==0){
                    bool Built=Towers.ContainsByPredicate([](const Tower& A){return A.Kind>=0;});
                    if(Twin()&&!Built)D.Banner(Wave.Tip,Ivory,HintY,601);
                    else if(!Built)D.Banner(TEXT("点击路边的 ＋ 选择塔楼    ·    弯道能覆盖更长的路段"),Ivory,HintY,554);
                    else D.Banner(TEXT("点塔可升级    ·    按空格开始第一波"),Ivory,HintY,403);
                }else D.Banner(Wave.Tip,Ivory,HintY,633);
            }
        }
        Toolbar(D);
        const int Kind=ForecastKind(D);
        if(Kind>=0)IntelPanel(D,Kind);
        else ImpactReadout(D);
    }
}
