#include "VielleForm.h"
namespace Vielle {
const TCHAR* const Names[Parts]={TEXT("box"),TEXT("rump"),TEXT("lid"),TEXT("wheel"),TEXT("crank"),TEXT("neck"),TEXT("head"),TEXT("jaw"),TEXT("armupper"),TEXT("armlower"),TEXT("armhand"),TEXT("palm"),TEXT("thigh"),TEXT("shin"),TEXT("spike"),TEXT("peg"),TEXT("string")};
namespace {
// Shoulder and hub are given for the right side. Hind and LidAt are measured from the waist hinge, JawAt, Chin and Palate in the head.
const FVector Axle(46,0,-8),Hub(-13,12,1),Waist(-29,0,13),Nape(33,0,50),Shoulder(10,12,43),Fore(22,35,21),Hind(-24,33,4),LidAt(-45,0,8);
const FVector CrownAt(-4.5,0,9),JawAt(2.2,0,-6.6),Chin(4.7,0,-5.75),Palate(7,0,-6.3);
constexpr double ThighLong=86,ShinLong=134,SpikeLong=44,Throat=118,Upper=52,Lower=49,Grip=9.5,Throw=17,Drum=36,HandIn=11,HandOut=21;

FPose Shift(const FVector& At){FPose O;O.T=At;return O;}
FPose Bone(const FVector& At,const FVector& To,const FVector& Side){      // x runs along the bone
    FPose O;O.T=At;O.X=(To-At).GetSafeNormal();O.Y=(Side-O.X*(Side|O.X)).GetSafeNormal();O.Z=O.X^O.Y;return O;
}
FVector Bend(const FVector& A,const FVector& B,double L1,double L2,const FVector& Way){      // the middle joint of two bones
    const FVector D=B-A;const double L=FMath::Clamp(D.Length(),FMath::Abs(L1-L2)+.5,L1+L2-.5);const FVector Z=D.GetSafeNormal(),Pole=(Way-Z*(Way|Z)).GetSafeNormal();
    const double X=(L1*L1+L*L-L2*L2)/(2*L);return A+Z*X+Pole*FMath::Sqrt(FMath::Max(L1*L1-X*X,0.));
}
double Vertebra(int32 i){return 1-.5*i/(Bones-1);}                       // each a little smaller than the one before
double Whole(){double All=0;for(int32 i=0;i<Bones;i++)All+=Vertebra(i);return All;}
// A curve of fixed length from the chest to the crown. When the head comes closer it has to buckle like a heron's.
void Spine(const FVector& A,const FVector& B,const FVector& Leave,const FVector& Arrive,const FVector& Side,FPose* Out){
    constexpr int32 N=32;FVector P[N+1];double Run[N+1],Lo=2,Hi=Throat*1.6;
    auto Lay=[&](double H){
        const FVector C=A+Leave*H,D=B-Arrive*H;Run[0]=0;
        for(int32 i=0;i<=N;i++){const double T=i/double(N),U=1-T;P[i]=A*(U*U*U)+C*(3*U*U*T)+D*(3*U*T*T)+B*(T*T*T);if(i)Run[i]=Run[i-1]+(P[i]-P[i-1]).Length();}
        return Run[N];
    };
    for(int32 k=0;k<12;k++){const double H=(Lo+Hi)*.5;if(Lay(H)<Throat)Lo=H;else Hi=H;}
    Lay((Lo+Hi)*.5);
    const double All=Whole();int32 At=1;
    auto On=[&](double S){S*=Run[N]/All;while(At>1&&Run[At-1]>S)At--;while(At<N&&Run[At]<S)At++;return FMath::Lerp(P[At-1],P[At],FMath::Clamp((S-Run[At-1])/FMath::Max(Run[At]-Run[At-1],1e-4),0.,1.));};
    double S=0;for(int32 i=0;i<Bones;i++){const double L=Vertebra(i);const FVector From=On(S);Out[i]=Bone(From,On(S+L),Side);S+=L;}
}
}
FPose Spin(const FVector& At,double Pitch,double Yaw,double Roll){
    const double K=PI/180,SP=FMath::Sin(Pitch*K),CP=FMath::Cos(Pitch*K),SY=FMath::Sin(Yaw*K),CY=FMath::Cos(Yaw*K),SR=FMath::Sin(Roll*K),CR=FMath::Cos(Roll*K);
    FPose O;O.T=At;O.X=FVector(CP*CY,CP*SY,SP);O.Y=FVector(SR*SP*CY-CR*SY,SR*SP*SY+CR*CY,-SR*CP);O.Z=FVector(-(CR*SP*CY+SR*SY),CY*SR-CR*SP*SY,CR*CP);return O;
}
void FStance::Ease(const FStance& To,double K,double Quick){
    auto L=[&](double& A,double B,double T){A=FMath::Lerp(A,B,T);};
    At=FMath::Lerp(At,To.At,K);L(Pitch,To.Pitch,K);L(Yaw,To.Yaw,K);L(Roll,To.Roll,K);L(Flex,To.Flex,K);L(Wide,To.Wide,K);L(Lid,To.Lid,K);L(Out,To.Out,K);L(Hood,To.Hood,K);
    Crown=FMath::Lerp(Crown,To.Crown,Quick);L(Nod,To.Nod,Quick);L(Face,To.Face,Quick);L(Tilt,To.Tilt,Quick);L(Jaw,To.Jaw,Quick);
    Grab=FMath::Lerp(Grab,To.Grab,K);L(Reach,To.Reach,K);
}
static FStance Make(FVector At,double Pitch,double Roll,double Flex,double Wide,FVector Crown,double Hood,double Nod,double Face,double Tilt,double Jaw,double Lid,double Out,FVector A,FVector B,FVector C,FVector D){
    FStance S;S.At=At;S.Pitch=Pitch;S.Roll=Roll;S.Flex=Flex;S.Wide=Wide;S.Crown=Crown;S.Hood=Hood;S.Nod=Nod;S.Face=Face;S.Tilt=Tilt;S.Jaw=Jaw;S.Lid=Lid;S.Out=Out;S.Foot[0]=A;S.Foot[1]=B;S.Foot[2]=C;S.Foot[3]=D;return S;
}
FStance Asleep(){return Make({0,0,60},2,0,2,38,{88,34,74},.15,-34,38,62,0,2,0,{62,62,0},{34,-64,0},{-112,60,0},{-86,-62,0});}
FStance Creeping(){return Make({0,0,72},4,0,-4,52,{106,0,122},.1,6,0,14,4,4,1,{44,74,0},{36,-74,0},{-92,72,0},{-96,-74,0});}
FStance Listening(){return Make({0,0,106},7,-4,7,34,{84,0,196},.2,-4,0,34,0,3,1,{42,68,0},{36,-68,0},{-78,66,0},{-88,-64,0});}
FStance Winding(){return Make({0,0,106},15,0,14,46,{94,0,192},.5,-10,0,-30,14,24,1,{52,74,0},{42,-76,0},{-78,66,0},{-90,-66,0});}
FStance Charging(){return Make({0,0,108},-3,0,-6,34,{112,0,172},.8,-4,0,9,24,38,0,{52,54,0},{52,-54,0},{-78,52,0},{-78,-52,0});}
FStance Shredding(){return Make({0,0,118},17,0,20,40,{98,0,212},.35,-44,0,20,30,46,0,{84,72,0},{84,-72,0},{-66,62,0},{-84,-62,0});}
FStance Hanging(){return Make({0,0,66},-7,6,-6,58,{112,22,72},.05,-52,14,40,20,34,1,{62,78,0},{50,-80,0},{-88,76,0},{-98,-76,0});}
FStance Fallen(){return Make({0,0,32},-4,17,5,74,{104,44,18},-.2,-8,40,74,34,52,1,{96,96,0},{86,-92,0},{-128,88,0},{-134,-90,0});}

void Place(const FStance& S,uint8 Holding,const FVector& Sway,TArray<FPlaced>& O){
    O.Reset();
    auto Add=[&](EPart Part,const FPose& At,const FVector& Grow=FVector::OneVector,bool Left=false,int32 Id=0){FPlaced P;P.Part=Part;P.At=At;P.Grow=Grow;P.Left=Left;P.Id=Id;O.Add(P);};
    const FPose B=Spin(S.At,S.Pitch,S.Yaw,S.Roll),R=B*Spin(Waist,-S.Flex,0,0);const FVector Side=B.Y,Up=B.Z,Fwd=B.X;
    Add(Box,B);Add(Rump,R);Add(Lid,R*Spin(LidAt,S.Lid,0,0));Add(Wheel,B*Spin(Axle,S.Wheel,0,0));
    const FPose C=B*Spin(Hub+FVector(0,3.5*S.Out,0),S.Crank,0,0);Add(Crank,C);
    // The neck rises off the chest, curls over and holds the head by its open crown.
    FPose H=Spin(FVector::ZeroVector,S.Nod,S.Face,S.Tilt);H.T=S.Crown-H.Dir(CrownAt);const FVector Root=B.Out(Nape),Way=S.Crown-Root;Add(Head,H);
    const FPose Jaws=H*Spin(JawAt,-S.Jaw,0,0);Add(Jaw,Jaws);
    const double Each=Throat/Whole(),Level=FMath::Clamp(1.6-1.6*Way.Z/90,0.,1.);FPose Ring[Bones];
    Spine(Root,S.Crown,(Up-Fwd*S.Hood).GetSafeNormal(),(H.Z*-FMath::Lerp(.95,.35,Level)+H.X*FMath::Lerp(.35,.9,Level)).GetSafeNormal(),Side,Ring);
    for(int32 i=0;i<Bones;i++){
        const double G=Vertebra(i)*Each/10,Sy=i&1?-1:1;Add(Neck,Ring[i],FVector(G),false,i);
        if(i>0&&i<11)Add(Peg,Ring[i]*Spin(FVector(5*G,0,1.2*G),0,0,-24*Sy),FVector(G),Sy<0,i);
    }
    // Both hands stay on the one handle, whatever it costs the elbows.
    for(int32 k=0;k<2;k++){
        const double Sy=k?-1:1,Loose=k?S.Reach:0;const FVector Sh=B.Out(FVector(Shoulder.X,Shoulder.Y*Sy,Shoulder.Z));
        FVector Hold=C.Out(FVector(Throw,k?HandOut:HandIn,0)),Pole=k?Up*.8-Fwd*.5-Side*.35:Up*.9-Fwd*.25+Side*.3,Along,Wrist,El;
        if(Loose>0){Hold=FMath::Lerp(Hold,S.Grab,Loose);Pole=FMath::Lerp(Pole,Up*.5-Side*.8,Loose);}
        const double Most=Upper+Lower-2;double Slide=0;Along=(Hold-Sh).GetSafeNormal();
        for(int32 i=0;i<4;i++){
            Along=(Loose>0?Along:Along-Side*(Along|Side)).GetSafeNormal();Wrist=Hold-Along*Grip;const FVector To=Wrist-Sh;
            Slide=FMath::Max(To.Length()-Most,0.);El=Bend(Sh,Slide>0?Sh+To.GetSafeNormal()*Most:Wrist,Upper,Lower,Pole);Along=Hold-El;
        }
        const FVector End=Slide>0?El+(Wrist-El).GetSafeNormal()*Lower:Wrist;FVector Hinge=((End-El).GetSafeNormal()^(El-Sh).GetSafeNormal()).GetSafeNormal();if((Hinge|Side)<0)Hinge=-Hinge;
        Add(ArmUpper,Bone(Sh,El,Hinge),FVector::OneVector,k==1,k);Add(ArmLower,Bone(El,End,Hinge),FVector::OneVector,k==1,k);
        if(Slide>1){const FVector On=(Wrist-End).GetSafeNormal();Add(String,Bone(End-On*6,Wrist,Side),FVector((Wrist-End).Length()+6,3.2,3.2),false,-1);}      // the hand slides out on a rod
        if(Loose>.15)Add(Palm,Bone(Wrist,Hold,(Side-Up*.4).GetSafeNormal()),FVector::OneVector,k==1,k);else Add(ArmHand,Bone(Wrist,Hold,Side),FVector::OneVector,k==1,k);
    }
    for(int32 i=0;i<4;i++){
        const double Sy=i&1?-1:1,W=S.Wide*PI/180;const FPose& P=i<2?B:R;const FVector& J=i<2?Fore:Hind;
        const FVector Hip=P.Out(FVector(J.X,J.Y*Sy,J.Z)),F=S.Foot[i],K=Bend(Hip,F,ThighLong,ShinLong+SpikeLong,Up*.4-Fwd*FMath::Cos(W)+Side*(Sy*FMath::Sin(W)));
        FVector Out=((F-K).GetSafeNormal()^(K-Hip).GetSafeNormal()).GetSafeNormal();if((Out|Side)<0)Out=-Out;        // the knee's hinge
        const FPose L=Bone(K,F,Out);Add(Thigh,Bone(Hip,K,Out),FVector::OneVector,Sy<0,i);Add(Shin,L,FVector::OneVector,Sy<0,i);Add(Spike,L*Shift(FVector(ShinLong,0,0)),FVector::OneVector,Sy<0,i);
    }
    // Strings: from the bridge in the jaw to the wheel, a short run over the wheel, then under the top edge of the box. A torn one hangs from the jaw.
    for(int32 i=0;i<Voices;i++){
        const double Y=i<3?i-4.:i-1.,M=i-2.5;const FVector Bridge=Jaws.Out(Chin+FVector(0,M*1.2,.06*M*M)),Pin=H.Out(Palate+FVector(0,M*.8,0));
        Add(String,Bone(Pin,Bridge,Side),FVector((Bridge-Pin).Length(),1,1),false,i);
        const FPose W=B*Shift(Axle);const FVector In=W.In(Bridge);
        const double D=FMath::Max(FMath::Sqrt(In.X*In.X+In.Z*In.Z),1.),A=FMath::Atan2(In.Z,In.X)+FMath::Acos(FMath::Clamp(Drum/D,0.,1.));
        const FVector T=W.Out(FVector(Drum*FMath::Cos(A),Y,Drum*FMath::Sin(A))),E=W.Out(FVector(-9,Y,Drum-.6));
        if(Holding>>i&1){Add(String,Bone(Bridge,T,Side),FVector((T-Bridge).Length(),1,1),false,i);Add(String,Bone(T,E,Side),FVector((E-T).Length(),1,1),false,i);continue;}
        const double Long=26+7*FMath::Sin(i*2.7);const FVector Mid=Bridge+(FVector(0,0,-1)+Sway*.5+Side*(.10*M)).GetSafeNormal()*Long*.55,Low=Mid+(FVector(0,0,-1)+Sway*1.1+Side*(.22*M)+Fwd*.5).GetSafeNormal()*Long*.45;
        Add(String,Bone(Bridge,Mid,Side),FVector((Mid-Bridge).Length(),1,1),false,i);Add(String,Bone(Mid,Low,Side),FVector((Low-Mid).Length(),1,1),false,i);
    }
}
}
