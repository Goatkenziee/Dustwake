#include "Weight.h"
#include "Arsenal.h"
#include "Relay.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
namespace {
// In the order of the slots. What one feels first is the first number, what one remembers is how it comes back.
constexpr FWeight::FGun Guns[]={
	//  Back   Up Side  Nose Twist Roll  Seat  Turn  Dead  Shiver Hertz Lean
	{   74,   12,  6,    98,  44,   74,   27,   24,   .62f, .03f, 19,   .2f },   // CINDER      three dry blows, a hard stop
	{  172,   48,  6,   250,  30,   95,   14,   11.5f,.60f, 0,     0,   .7f },   // VESPERS     a door that is kicked open
	{  205,   30,  4,   178,  16,   52,   12.5f,10.5f,.68f, 0,     0,   .9f },   // KNELL       the whole shoulder goes back
	{   92,   24, 11,    96,  60,  104,   21,   18.5f,.48f, .02f, 12,   .1f },   // TIMMY II    a hammer that sways from side to side
	{   64,   12,  6,    70,  46,   72,   31,   29,   .58f, .05f, 27,   .35f},   // WREN        quick and thin, it rattles
	{   30,    8,  4,    27,  18,  104,   33,   21,   .80f, .035f,23,   1   },   // RUSH-9      hardly a blow: the bobbins turn it in the hand
	{  118,   36,  3,   128,  18,  -58,   16,   13.5f,.33f, .02f, 15,   .9f },   // OXIDE       it pushes, and then the magnets let it swing out
	{   42,   62, 14,    60,  42,   58,   34,   29,   .60f, .08f, 24.5f,.0f },   // RIPSAW-9    a sewing machine: up and down, never still
	{   98,   20,  4,   112,  30,  132,   18,   15,   .42f, .03f,  9,   1   },   // TOCSIN      a weight falls to one side with every blow
	{  132,   92,  7,   300,  34,   98,   13.5f,11,   .58f, 0,     0,   .6f },   // LITANY      the muzzle goes to the ceiling
	{   66,  -14,  0,   -46,   6,  -20,    9,    8,   .92f, .03f, 21,   1   },   // PRISM       light has no kick: it only leans on the arm
	{   96,   60, 11,   300,  52,   30,   19,   17,   .64f, 0,     0,   .6f },   // VIGIL       a light rifle and a big round: the muzzle jumps up and is back at once, and then comes the lever
	{   88,    6,  9,    46,  34,   84,   14,   11,   .44f, .06f,  8.9f,.25f},   // HARROW      it hardly climbs. The whole of it shakes, like a cart on cobbles
	{   46,   26,  5,    88,  26,   34,   27,   23,   .70f, 0,     0,   .4f },   // COMPLINE    a nod: the felt swallows most of the blow before the wrist hears of it
};
static_assert(UE_ARRAY_COUNT(Guns)==Arsenal::Count);
// Three slow waves that never meet: hands are never still, and never the same twice.
double Drifts(double T,double A){return .52*FMath::Sin(T*.73+A)+.31*FMath::Sin(T*1.61+A*2.3)+.17*FMath::Sin(T*2.93+A*4.1);}
}
const FWeight::FGun& FWeight::Of(int32 Slot){return Guns[FMath::Clamp(Slot,0,int32(Arsenal::Count)-1)];}
void FWeight::Shot(const ARunner& R,bool First,int32 Round,float Force)
{
	const auto& G=Of(R.GunId());
	// From side to side, but not like a clock: the third and the seventh round go astray.
	static constexpr float Ways[]={1,-.72f,.86f,-1,.55f,-.9f,-.38f,.95f,-.66f,.78f,-1,.6f};
	const float Way=Ways[Round%UE_ARRAY_COUNT(Ways)],Aside=FMath::Lerp(Way,1.f,G.Lean),Hard=Force*(1+.13f*Ways[(Round*5+3)%UE_ARRAY_COUNT(Ways)]);
	// The first blow finds a loose shoulder, the ones behind it a braced one.
	const float Loose=First?1.12f:.80f;
	Speed+=FVector(-G.Back*Loose,G.Side*Aside,G.Up)*Hard;Rate+=FVector(G.Nose*Loose,G.Twist*Aside,G.Roll*Aside)*Hard;
	// The lever: down, and home again. One feels both in the other hand.
	if(R.GunId()==Arsenal::Box){constexpr auto L=Arsenal::Lever;Lates.Add({L.Down+.05f,FVector(5,-3,-30),FVector(-44,-12,-26)});Lates.Add({L.Upped-.012f,FVector(-6,2,38),FVector(58,8,34)});}
	Buzz=FMath::Min(1.f,Buzz+.5f);Smokes=FMath::Min(1.6f,Smokes+(R.GunId()==1||R.GunId()==9||R.GunId()==2||R.GunId()==Arsenal::Box?.8f:.11f));
}
void FWeight::Step(bool OnLeft,float Fast,bool Low)
{
	const float Q=(OnLeft?-1:1)*(Low?.4f:1.f);Speed+=FVector(-1.5,Q*3.2,-6.5)*(1+1.5*Fast);Rate+=FVector(-7,Q*3.5,Q*9)*(1+1.3*Fast);
}
void FWeight::Land(float Fall)
{
	const float K=FMath::Clamp(Fall/420,.25f,2.2f);Speed+=FVector(-9,0,-52)*K;Rate+=FVector(-46,8,26)*K;
}
void FWeight::Leave(){Speed+=FVector(-3,0,-15);Rate+=FVector(16,0,-7);}
void FWeight::Load(const ARunner& R,int32 Stage)
{
	// The call comes a little before the hand does, so that sound and picture meet. See Ear::Load.
	auto Then=[&](float Phase,const FVector& Push,const FVector& Turn){Lates.Add({FMath::Max(0.f,(Phase-R.LoadPhase())*R.LoadSpan()),Push,Turn});};
	constexpr auto L=Arsenal::Reload;
	if(Stage==0)Then(L.Out,FVector(2,-4,-26),FVector(-36,-12,-20));                    // torn out downwards
	else if(Stage==2)Then(L.Home,FVector(-4,2,32),FVector(42,10,14));                  // home
	else if(Stage==3)Then(L.Palm,FVector(-3,4,54),FVector(74,-8,30));                  // and the palm under it
	else if(Stage==4){Then(L.Back,FVector(-24,5,3),FVector(20,14,-34));Then(L.Shut,FVector(30,-3,-4),FVector(-26,-9,20));}      // the knob: torn back, and let go
}
FVector FWeight::Breath(const ARunner& R) const
{
	// Tired arms let it sink and rise twice as far, and twice as fast.
	const double Tired=1-FMath::Clamp(double(R.Stamina)/60,0.,1.),T=Time*(1+.9*Tired),K=1+1.7*Tired;const auto& G=Of(R.GunId());
	return FVector(0,0,1.3*Loft)+FVector(.10*Drifts(T,1.3),.17*Drifts(T,4.2),.21*FMath::Sin(T*1.85)+.12*Drifts(T,2.6))*K+FVector(0,.6,1)*(G.Shiver*Buzz*FMath::Sin(Time*G.Hertz*2*PI));
}
void FWeight::Tick(const ARunner& R,const FRotator& Turned,float Aim,float D)
{
	if(D<=0)return;
	const auto& Gear=R.Gear();const auto& G=Of(R.GunId());const double Heavy=Gear.Gun.Weight,Off=1-Aim;
	// The eyes turn at once, iron does not: for a moment it goes on pointing where one looked before. With the sights at the eye the wrists are locked.
	const double Lag=(.27*Off+.020*Aim)*Heavy,Yaw=FMath::Clamp(FRotator::NormalizeAxis(Turned.Yaw),-24.,24.),Pitch=FMath::Clamp(FRotator::NormalizeAxis(Turned.Pitch),-18.,18.);
	Tip.Y-=Yaw*Lag;Tip.X-=Pitch*Lag*.85;Tip.Z+=Yaw*Lag*.42;At.Y-=Yaw*Lag*.34;At.Z-=Pitch*Lag*.30;
	// The body starts, stops and turns under it.
	const FVector Now=FRotator(0,R.GetActorRotation().Yaw,0).UnrotateVector(R.GetVelocity());
	if(Had){
		const FVector More=(Now-Went).GetClampedToMaxSize(420);const double K=.10*(1-.72*Aim);
		Speed+=FVector(-More.X*K*.75,-More.Y*K,0);Rate+=FVector(-More.X*.085,-More.Y*.10,More.Y*.24)*(1-.75*Aim);
	}
	Went=Now;Had=true;
	const bool Slides=R.Skid>0;
	if(Slides!=Slid){Slid=Slides;if(Slides){Speed+=FVector(-16,-4,-62);Rate+=FVector(-52,14,-85);}else{Speed+=FVector(5,2,24);Rate+=FVector(18,0,34);}}
	if(Slides&&(Rough-=D)<=0){
		// Joint after joint of the tiles, and the faster the sooner.
		const float Fast=FMath::Clamp(float(Now.Size2D())/700,.3f,1.3f);Rough=FMath::FRandRange(.035f,.075f)/Fast;const FVector Any=FMath::VRand();Speed+=Any*(11*Fast)*(1-.6*Aim);Rate+=FVector(Any.Z,Any.X,Any.Y)*(24*Fast)*(1-.75*Aim);
	}
	for(int32 i=Lates.Num()-1;i>=0;i--)if((Lates[i].In-=D)<=0){Speed+=Lates[i].Push;Rate+=Lates[i].Turn;Lates.RemoveAt(i);}
	// In the air nothing presses it into the hands.
	Loft=FMath::FInterpTo(Loft,R.GetCharacterMovement()->IsFalling()?1.f:0.f,D,6.f);
	const double Seat=G.Seat/FMath::Sqrt(Heavy)*(1+.10*Aim),Turn=G.Turn/FMath::Sqrt(Heavy)*(1+.14*Aim),Dead=FMath::Min(1.,G.Dead+.10*Aim);
	Time+=D;
	for(double Rest=FMath::Min(D,.1f);Rest>0;Rest-=1/240.){
		const double H=FMath::Min(Rest,1/240.);
		Speed+=(At*(-Seat*Seat)-Speed*(2*Dead*Seat))*H;At+=Speed*H;
		Rate+=(Tip*(-Turn*Turn)-Rate*(2*Dead*Turn))*H;Tip+=Rate*H;
	}
	// Nothing ever leaves the hands.
	At.X=FMath::Clamp(At.X,-13.,5.);At.Y=FMath::Clamp(At.Y,-5.,5.);At.Z=FMath::Clamp(At.Z,-7.,6.);Tip.X=FMath::Clamp(Tip.X,-14.,21.);Tip.Y=FMath::Clamp(Tip.Y,-11.,11.);Tip.Z=FMath::Clamp(Tip.Z,-15.,15.);
	Buzz=FMath::Max(0.f,Buzz-D*3.2f);Smokes=FMath::Max(0.f,Smokes-D*.42f);
	// What is still in the barrel comes out when it is quiet again.
	if(Smokes>.30f&&R.RecentShot<=0&&(Wisp-=D)<=0&&!R.IsRolling()&&R.StowBlend<.2f){
		Wisp=.052f;const FVector At_=R.MuzzleAt();
		for(TActorIterator<ADistrict> I(R.GetWorld());I;++I){I->Emit(At_,At_+R.GetVelocity()*.55+FVector(0,0,10+22*Smokes),18,9);break;}
	}
}
