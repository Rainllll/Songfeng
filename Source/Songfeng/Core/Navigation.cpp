#include "Core/Session.h"
using namespace Pine;

void FPassSession::MenuNavigation(APassTable& Table)
{
    if(Page==EViewPage::Board||Page==EViewPage::Error)return;
    // Mouse motion takes control back. A parked cursor must not compete with
    // the keyboard highlight, and holding a mouse button never activates it.
    if(Ctrl.Held||Ctrl.Left||Ctrl.Right||(Ctrl.Pointer-NavMouse).SizeSquared()>1.)NavId=-1;
    if(Ctrl.Held||Ctrl.Left||Ctrl.Right||Page==EViewPage::Guide||Zones.IsEmpty())return;
    const bool Tab=Ctrl.Tap(EKeys::Tab);
    const int Horizontal=int(Ctrl.Tap(EKeys::Right))-int(Ctrl.Tap(EKeys::Left));
    const int Vertical=int(Ctrl.Tap(EKeys::Down))-int(Ctrl.Tap(EKeys::Up));
    if(Page==EViewPage::Chapters&&Horizontal)return;
    if(!Tab&&!Horizontal&&!Vertical){
        if(NavId>0&&Ctrl.Accept())Ctrl.Button=NavId;
        return;
    }
    TArray<int,TInlineAllocator<16>> Active;
    int Index=INDEX_NONE;
    for(int K=0;K<Zones.Num();K++){
        if(Zones[K].Id<=0)continue;
        if(Zones[K].Id==NavId)Index=Active.Num();
        Active.Add(K);
    }
    if(Active.IsEmpty())return;
    const int Count=Active.Num();
    if(Tab){
        bool Reverse=Ctrl.Down(EKeys::LeftShift)||Ctrl.Down(EKeys::RightShift);
        Index=Index==INDEX_NONE?(Reverse?Count-1:0):(Index+(Reverse?-1:1)+Count)%Count;
    }else{
        // Prefer the next row/column whose span lines up with the current
        // control. This keeps two-column menus usable at any aspect ratio.
        if(Index==INDEX_NONE){
            Index=0;
            int Default=Page==EViewPage::Title&&!HasSave?Action::Campaign:
                Page==EViewPage::Title||Page==EViewPage::Report||Page==EViewPage::Chapters?112:
                Page==EViewPage::Review?Action::ReviewBack:
                Page==EViewPage::Settings?Action::Quality+Table.Records->Picture:110;
            for(int K=0;K<Count;K++)if(Zones[Active[K]].Id==Default)Index=K;
        }
        const Box2& From=Zones[Active[Index]].Bounds;
        const P Axis=Horizontal?P(Horizontal,0):P(0,Vertical);
        const P Cross(-Axis.Y,Axis.X);
        double BestScore=1.e12;
        for(int K=0;K<Count;K++){
            const Box2& To=Zones[Active[K]].Bounds;
            P Delta=To.Center()-From.Center();
            const double Along=Delta|Axis;
            if(Along<10.)continue;
            const double Side=FMath::Abs(Delta|Cross);
            const double Span=Horizontal?From.H+To.H:From.W+To.W;
            // A diagonal shortcut must never outrank a neighbour in this row.
            const double Gap=FMath::Max(0.,Side-Span*.5);
            const double Score=Along+Side*.36+(Gap>0.?10000.+Gap*2.:0.);
            if(Score<BestScore){Index=K;BestScore=Score;}
        }
    }
    int Picked=Zones[Active[Index]].Id;
    if(Picked!=NavId){Table.PlayCue(Touch);HoverSince=Time;}
    NavId=Picked;NavMouse=Ctrl.Pointer;
}
