// Songfeng. Vertex RGB is linear paint and vertex alpha is the Finish id.
// All frequencies are in centimetres. Keep the world-space pattern still as the camera moves.
struct Brush
{
    float hash(float2 p){
        float3 q=frac(p.xyx*float3(.1031,.1030,.0973));
        q+=dot(q,q.yzx+33.33);
        return frac((q.x+q.y)*q.z);
    }
    float noise(float2 p){
        float2 u=frac(p),i=floor(p);u=u*u*(3.-2.*u);
        return lerp(lerp(hash(i),hash(i+float2(1.,0.)),u.x),
                    lerp(hash(i+float2(0.,1.)),hash(i+1.),u.x),u.y);
    }
    float mottling(float2 p){
        return .58*noise(p)+.3*noise(float2(-p.y,p.x)*2.4+13.2)+.12*noise(p*5.7);
    }
};
Brush B;
float3 base=Pigment.rgb;
float3 pos=Place.xyz;
float3 n=normalize(Facing.xyz);
float3 eye=normalize(EyeDir.xyz);
float sky=saturate(.5+.5*n.z);
float facing=saturate(dot(eye,n));
float edge=(1.-facing)*(1.-facing);
float kind=floor(FinishCode*255.+.5);
float2 uv=pos.xy+pos.z*float2(.55,.77);
float2 xz=float2(dot(pos.xy,float2(.87,.47)),pos.z);
float2 orient=lerp(xz,uv,abs(n.z));
float grain=B.noise(orient*.126);
float3 fleck=0.;
float ambient=.145;
Microsurface=.82;
Spec=.24;
MetalAmount=0.;

if(kind==10.){ // Meadow. Broad cool patches, gold leaf flecks, tapered grass strokes.
    float2 q=pos.xy;
    float root=B.mottling(q*.0147);
    float mat=B.noise(q*.049+root*2.);
    float frond=B.noise(float2(.137*q.x+.042*q.y,q.y*.069)+mat);
    base*=lerp(float3(.62,.78,.83),float3(1.27,1.17,.83),smoothstep(.23,.75,root));
    base*=.84+.25*mat+.075*grain+.085*(frond-.5);
    base+=float3(.042,.039,.007)*smoothstep(.65,.89,frond)*smoothstep(.38,.8,root);
    base+=float3(.13,.074,.01)*smoothstep(.79,.97,grain)*smoothstep(.55,.83,mat);
    Microsurface=.96;Spec=.075;ambient=.13;
}else if(kind==20.||kind==21.){ // Buff granite paving, quartz, dry earth at the edges.
    float wash=B.mottling(uv*.024);
    float dry=B.noise(uv*.083+wash);
    base*=.81+.24*wash+.1*dry+.049*grain;
    base*=lerp(float3(.94,.9,.91),float3(1.06,1.05,1.),smoothstep(.27,.73,wash));
    base+=smoothstep(.77,.94,grain)*float3(.037,.035,.022);
    Microsurface=.94-.18*wash;Spec=.15;ambient=.14;
}else if(kind==30.){ // Jade stream, shallow banks, reflections and moving caustic ribbons.
    float2 p=float2(pos.x+1194.+131.*sin((pos.y+410.)*.0036),pos.y);
    float shallow=smoothstep(44.,95.,abs(p.x));
    float2 t=float2(.3,1.)*Seconds;
    float2 w=float2(p.x*.033,p.y*.043)-t*.78;
    float dist=B.noise(w*.45-t*.13);
    float2 ripple=float2(B.noise(w+dist*2.),B.noise(w.yx*.93+dist-t*.21));
    float strand=abs(ripple.x-.52);
    float glints=smoothstep(.7,.88,B.noise(float2(p.x*.048,p.y*.156)-t*2.6+dist*8.));
    float caustic=(1.-smoothstep(.008,.071,strand))*smoothstep(.33,.71,ripple.y);
    float swirl=sin(p.y*.19-t.y*2.+ripple.y*9.+dist*7.);
    float sun=smoothstep(.91,1.,swirl)*smoothstep(.52,.82,ripple.x);
    base*=float3(.65,.87,.89)+.39*dist+.1*(ripple.y-.5);
    base+=shallow*float3(.026,.085,.058);
    fleck=float3(.16,.85,.81)*(caustic*.161+glints*.5+sun*.245);
    fleck+=float3(.84,1.,.96)*smoothstep(.87,.99,shallow)*(.06+.35*glints);
    Microsurface=.29+.19*ripple.x;Spec=.47;MetalAmount=.06;ambient=.29;
}else if(kind==40.){ // Carved timber
    float2 cut=float2(pos.x+pos.z*.74,pos.y-pos.z*.29);
    float wave=B.noise(cut*.031);
    base*=.8+.27*wave+.12*B.noise(float2(cut.x*.21,cut.y*.033)+wave*1.7);
    Microsurface=.71;Spec=.24;
}else if(kind==50.||kind==60.){ // Leaf clusters and layered pine boughs
    float vein=B.noise(uv*.074+pos.z*.022);
    float wash=B.noise(uv*.019+pos.z*.03);
    base*=.76+.3*wash+.21*vein;
    base+=float3(.07,.045,.004)*smoothstep(.57,.92,grain)*sky;
    fleck=base*edge*(kind==50.?.2:.12)*float3(1.35,1.16,.73);
    Microsurface=.89;Spec=.165;ambient=.175;
}else if(kind==70.){ // Split slate
    float vein=B.mottling(uv*.044);
    base*=.76+.34*vein+.13*grain;
    fleck+=sky*float3(.013,.016,.018)*smoothstep(.65,.83,vein);
    Microsurface=.86;Spec=.23;
}else if(kind==80.){ // Glazed roof
    Microsurface=.39;Spec=.44;MetalAmount=.065;
    fleck=edge*float3(.018,.049,.06);
}else if(kind==90.){ // Brass
    Microsurface=.32;Spec=.6;MetalAmount=.38;ambient=.29;
    fleck=edge*float3(.13,.08,.036);
}else{
    base*=.954+.085*grain;
}
float2 broad=pos.xy*.00165;
float pool=B.noise(broad)+.44*B.noise(broad*2.17);
float open=smoothstep(.28,1.01,pool);
base*=lerp(float3(.79,.885,.99),float3(1.08,1.045,.986),open);
float3 wrap=lerp(float3(.69,.88,1.26),float3(1.03,1.04,1.1),sky);
BounceLight=base*ambient*wrap+fleck+float3(.009,.013,.023)*(1.-sky)*.63;
return saturate(base);
