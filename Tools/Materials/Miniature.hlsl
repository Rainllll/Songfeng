// A miniature uses local vertex colour and a broad, view-dependent reflection.
// No world-locked surface texture on moving troops.
float3 c=Pigment.rgb;
float3 n=normalize(Facing.xyz);
float3 view=normalize(EyeDir.xyz);
float rim=1.-saturate(dot(n,view));rim*=rim;
float top=saturate(.48+.52*n.z);
float kind=floor(FinishCode*255.+.5);
float3 shine=0.;
float bounce=.205;
Microsurface=.7;
Spec=.38;
MetalAmount=.025;
float3 ref=reflect(-view,n);
float sky=saturate(.48+.52*ref.z);
float band=smoothstep(.28,.75,sky);
bool gilt=(kind==90.)||(c.r>.55&&c.g>.18&&c.g<c.r*.85&&c.b<c.g*.48&&kind==255.);
if(gilt){
    Microsurface=.31;Spec=.63;MetalAmount=.46;bounce=.29;
    shine=float3(1.,.7,.31)*(.10*band+.25*rim+.15*pow(saturate(dot(ref,normalize(float3(-.25,.8,.72)))),18.));
}else if(kind==100.){
    Microsurface=.36;Spec=.49;MetalAmount=.34;
    shine=lerp(float3(.012,.007,.016),float3(.054,.077,.097),band)*(.29+.74*rim);
    shine+=float3(.092,.124,.14)*rim;
}else if(kind==120.){
    Microsurface=.24;Spec=.58;MetalAmount=.21;
    shine=float3(.10,.86,.96)*(.41+rim*1.37+band*.19);
}else if(kind==80.){
    Microsurface=.37;Spec=.48;MetalAmount=.09;
    shine=rim*float3(.041,.074,.087);
}else if(kind==40.){
    Microsurface=.65;Spec=.36;shine=c*.095*rim;
}else if(kind==70.){
    Microsurface=.87;Spec=.22;bounce=.15;
}else{
    Microsurface=.68;Spec=.33;
    shine=(float3(.047,.044,.052)+c*.21)*rim;
}
BounceLight=c*bounce*lerp(float3(.78,.93,1.3),float3(1.,1.035,1.12),top)+shine+float3(.009,.013,.024)*(1.-top);
return saturate(c);
