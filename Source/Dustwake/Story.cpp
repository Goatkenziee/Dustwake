#include "Relay.h"
#include "Story.h"
#include "Site.h"
#include "Haul.h"
#include "Walk.h"
#include "Earshot.h"
namespace Tale {
namespace {
const FChapter Chapters[]={
	{TEXT("FIRST ROUND"),
		TEXT("The post is dead, but the post office still has a door, and you have come through it. Good. Go into Saint Cecilia. Bring out three things that are worth the walk. Then we talk. C."),
		TEXT("Bring out three things worth the walk."),Carry,Nowhere,0,TEXT(""),TEXT(""),TEXT(""),TEXT(""),
		TEXT("You came back. Most do, the first time. You will have noticed that I type. I cannot speak. People get used to it. C."),90},
	{TEXT("ON LOAN"),
		TEXT("Second ward. One bed still has a chart at its foot. I need to know what it says. Read it there. Nothing in that house likes to hear paper being carried away. C."),
		TEXT("Read the chart in Ward Two."),Read,Chart,2.6f,TEXT("READ"),TEXT("the chart"),
		TEXT("MARA, conductor, line four. No speech since the fire in the depot. Voice of a healthy person lent on 4 November. To be returned:  and then a line, drawn with a ruler."),
		TEXT("Lent. That is what he called it. Come home now."),
		TEXT("People who could not speak came to him, and people who could were asked to lend. It was for a week. Everybody signed. I have seen the signatures. C."),130},
	{TEXT("SOMEBODY"),
		TEXT("The jars that glow have somebody in them. They hum when they are carried, so everything will hear you, and you cannot run with one. Bring one out all the same. C."),
		TEXT("Carry somebody out."),Soul,Nowhere,0,TEXT(""),TEXT(""),TEXT(""),TEXT(""),
		TEXT("Thank you. I have put them by the window, where it is warm. They have not stopped talking since. It is a good noise. C."),160},
	{TEXT("WHAT IS MISSING"),
		TEXT("In the X-ray room two plates still hang on the light box. One is a chest. Look at the other one and tell me what is missing. C."),
		TEXT("Look at the plates in the X-ray room."),Read,Plates,2.8f,TEXT("LOOK AT"),TEXT("the plates"),
		TEXT("C. V., seven years old. A neck from the side. The bones are all there. Where the voice should be there is a clean round hole. Nothing is broken. It was never made."),
		TEXT("So somebody kept it. I thought they had burned that one."),
		TEXT("You will want to ask who C. V. is. Not yet, please. Take the money and sleep. C."),150},
	{TEXT("WHERE THEY WENT"),
		TEXT("The jars left the wards through the tubes. In the Sorting Hall stands a brass bell with twelve necks. A routing card hangs on the counter. C."),
		TEXT("Read the routing card in the Sorting Hall."),Read,Card,2.6f,TEXT("READ"),TEXT("the routing card"),
		TEXT("ALL JARS, ALL WARDS: to the Stacks. None to be returned to the lender. Signed, Dr. Voss, Head of Listening. Third reminder."),
		TEXT("Third reminder. So somebody in there still sent them back. I would have liked to know who."),
		TEXT("Nine hundred people lent him something. He gave nothing back. I have the list now. I did not want the list. C."),170},
	{TEXT("TAKE NINE"),
		TEXT("He filmed everything. The projector still stands above the operating theatre, and the last reel is in it. Bring it to me. Do not watch it in there. C."),
		TEXT("Bring the reel from the theatre."),Fetch,Projector,3.2f,TEXT("TAKE"),TEXT("the last reel"),
		TEXT("The label says: TAKE NINE. SUBJECT C. Do not run the sound."),
		TEXT("You have it. Do not let it get wet, and do not let it get you killed."),
		TEXT("I watched it. Nine times he puts another voice into the same child. Nine times she opens her mouth, and it is not hers. Then he asks for the next one. C."),240},
	{TEXT("HEAD OF LISTENING"),
		TEXT("In the last weeks Voss worked in the Matron's office. He did not sleep in the bed there, but he wrote at the desk. The book is still open. C."),
		TEXT("Read the book in the Matron's office."),Read,Book,3.f,TEXT("READ"),TEXT("the open book"),
		TEXT("She will not keep one voice. So I will give her all of them at once. A machine can hold a note for longer than a person can. It only has to be taught to listen."),
		TEXT("Now you know what walks in there, and what it was for."),
		TEXT("That is the Choir. It was built to be the voice of one child. Nobody ever told it when to stop. C."),190},
	{TEXT("SHE LISTENS"),
		TEXT("The big ones that walk were bells once. They carry what the others hear. Silence one, and the house goes half deaf for a night. C."),
		TEXT("Silence one of the walking bells and get out."),Bell,Nowhere,0,TEXT(""),TEXT(""),TEXT(""),TEXT(""),
		TEXT("It was quiet here tonight. I had not known how loud it was. C."),280},
	{TEXT("THIRTEEN NAMES"),
		TEXT("Upstairs is the nursery. There is a blackboard with names on it. Read me the last one. And be quiet: the nurse is still in there with them. C."),
		TEXT("Read the blackboard in the nursery."),Read,Board,2.8f,TEXT("READ"),TEXT("the blackboard"),
		TEXT("CHOIR PRACTICE. Twelve names, and next to every name a note. Under them, in a child's hand, a thirteenth: CECILIA. Next to it there is nothing."),
		TEXT("Yes. That is how I wrote it. Go now, before she turns round."),
		TEXT("Now you know who types. The house is older than I am. He only thought the name over the gate was a good sign. Cecilia"),220},
	{TEXT("THE QUIET ROOM"),
		TEXT("There is a room upstairs with a bed, a chair and a tape machine. I know that room. I have never heard the tape. I would like you to hear it for me. Cecilia"),
		TEXT("Listen to the tape in the Quiet Room."),Read,Tape,8.f,TEXT("LISTEN TO"),TEXT("the tape"),
		TEXT("His voice, old already: Cecilia. I could not find yours. I looked in everybody. If you can hear this, let them go. I never could."),
		TEXT("Thank you. Do not say it to me in your own words. Just that."),
		TEXT("I have read your note eleven times. So he knew. All that time he knew. Cecilia"),240},
	{TEXT("LET THEM SING"),
		TEXT("The organ in the chapel holds the chord that keeps them in tune. Play it, and all of them will come to hear it. Play it anyway. Then run. Cecilia"),
		TEXT("Play the organ in the chapel, then get out alive."),Play,Organ,6.f,TEXT("PLAY"),TEXT("the organ"),
		TEXT("It breathes in. Then the whole hill hears it."),
		TEXT("I can feel it through the floor, from here. They are coming. RUN."),
		TEXT("They are out of tune now. They look for each other, and not for us. I have never slept so well. Cecilia"),420},
	{TEXT("NINE"),
		TEXT("Nine of them belong together. He took them last, for the last take: Mara, Ilo, June, Lev, Esme, Kai, Ro, Kit and Vena. Bring me all nine. Then I will do what he could not. Cecilia"),
		TEXT("Bring all nine home."),Nine,Nowhere,0,TEXT(""),TEXT(""),TEXT(""),TEXT(""),
		TEXT("They are all by the window now. Cecilia"),600}};
static_assert(UE_ARRAY_COUNT(Chapters)==Count,"twelve letters");
// Once in a lifetime each. The order must not change, the profile counts by it.
const FSaying Words[]={
	{TEXT("Bay"),TEXT("They came by train, and then in the ambulance. Nobody walked in here.")},
	{TEXT("Admissions"),TEXT("The one under the sheet is the saint. They covered her when it began.")},
	{TEXT("Registry"),TEXT("Nine hundred files. In every one the same page is missing.")},
	{TEXT("Matron"),TEXT("She wrote to the ministry twice. Both letters are still in the drawer.")},
	{TEXT("Porters"),TEXT("The porters wore felt soles. You will see why.")},
	{TEXT("Throat"),TEXT("The staff called this corridor the Throat. I do not think it was a joke.")},
	{TEXT("Court"),TEXT("On Sundays they were let out here to be silent in the sun.")},
	{TEXT("DayRoom"),TEXT("The piano is out of tune. Something in there keeps trying to repair it.")},
	{TEXT("Kitchen"),TEXT("Soup for nine hundred. It is still on the list for tomorrow.")},
	{TEXT("NightOffice"),TEXT("The night nurse counted breaths. She stopped at four hundred and one.")},
	{TEXT("Ward1"),TEXT("Ward One was for people who still hoped.")},
	{TEXT("Ward3"),TEXT("Ward Three was for people who had signed twice.")},
	{TEXT("Theatre"),TEXT("There are cork tiles under the paint, so that nobody upstairs would hear.")},
	{TEXT("Records"),TEXT("He never threw a name away. He only stopped reading them.")},
	{TEXT("Dispensary"),TEXT("What is left in the bottles still works. Mostly.")},
	{TEXT("Mortuary"),TEXT("These ones were quiet at the end. That is all he wrote down.")},
	{TEXT("Laundry"),TEXT("The water in the baths is warm. I do not know who heats it.")},
	{TEXT("Boiler"),TEXT("The hoist runs on the old steam. It is slow, and it screams.")},
	{TEXT("Nursery"),TEXT("She is asleep. Her nurse, I mean. Please keep it that way.")},
	{TEXT("Chapel"),TEXT("He bought the organ before he bought the beds.")},
	{TEXT("Sorting"),TEXT("Listen to the tubes. Something is still being delivered.")},
	{TEXT("Stacks"),TEXT("This is where he put them. Do not count the jars. I did.")},
	{TEXT("Dock"),TEXT("The train on the siding was the last one. It is still loaded.")},
	{TEXT("Terrace"),TEXT("From up here you can see the graveyard. It was full before we came.")}};
constexpr int32 Many=UE_ARRAY_COUNT(Words);static_assert(Many<=63,"one bit each");
}
const FChapter& Of(int32 Contract){return Chapters[FMath::Clamp(Contract-First,0,Count-1)];}
bool Keeps(int32 Contract){return Is(Contract)&&Of(Contract).Goal==Read;}
int32 Next(int32 Chapter,int32 Runs){return Chapter<Count?First+FMath::Max(0,Chapter):FMath::Max(0,Runs)%6;}
int32 Saying(const TCHAR* Room){for(int32 i=0;i<Many;i++)if(!FCString::Strcmp(Words[i].Room,Room))return i;return INDEX_NONE;}
const TCHAR* Line(int32 Index){return Words[FMath::Clamp(Index,0,Many-1)].Line;}
int32 Sayings(){return Many;}
const TCHAR* Asks=TEXT("They are all by the window now, and they have asked me something. I can keep them, and have nine voices. Or I can open the jars, and have none. He never let anybody choose. So I am asking you. Shall I open them? Cecilia");
const TCHAR* Opened=TEXT("They went out one after the other, and every one of them said goodbye. It is very quiet here. I can hear my own pen. This morning nine more jars came up with the tubes. He gave every nine the same nine names. It saved ink. Will you go again? Cecilia");
}
// Where the letter sends one. The level tool has written down where the thing really stands.
bool ARunner::TaleSpot(FVector& At)const
{
	if(!Site::Hospital||!Tale::Is(ContractId))return false;
	const auto Place=Tale::Of(ContractId).At;if(Place==Tale::Nowhere)return false;
	for(const auto& M:Site::Tales)if(M.A==Place){At=M.At();return true;}
	return false;
}
bool ARunner::TaleHere()const
{
	FVector At;if(Learned||!Active||Fading>0||!TaleSpot(At))return false;
	const FVector Feet=GetActorLocation();return FVector::Dist2D(At,Feet)<185&&FMath::Abs(At.Z-Feet.Z)<175;
}
void ARunner::TaleTick(float D)
{
	if(Reading<=0)return;
	const auto& L=Tale::Of(ContractId);
	// It takes a hand and it takes standing still.
	const TCHAR* Stops=!TaleHere()||FVector::Dist(GetActorLocation(),ReadFrom)>74?TEXT("walked away"):Heal>0||Tending?TEXT("mending"):Reload>0?TEXT("loading"):IsRolling()||Skid>0||Roped()?TEXT("moving"):RecentShot>0?TEXT("shooting"):nullptr;
	if(!Stops&&L.Goal==Tale::Fetch&&!Room()){Message(TEXT("The pack is full. It needs one free place."),1);Stops=TEXT("pack full");}
	if(Stops){UE_LOG(LogTemp,Display,TEXT("TALE letter=%d stopped at %.0f%%: %s"),ContractId-Tale::First,Reading*100,Stops);Reading=0;ForceNetUpdate();if(L.Goal==Tale::Play)RelayCue(6,ReadFrom);return;}
	Reading+=D/FMath::Max(.1f,L.Hold);if(Reading<1)return;
	Reading=0;Learned=true;
	if(L.Goal==Tale::Fetch){Things.Add(uint8(Haul::Reel));Cargo++;Value+=Haul::Worth(Haul::Reel);Found(uint8(Haul::Reel),1);}
	if(L.Goal==Tale::Play){
		// Everything on the hill hears it, and what is close by comes at once.
		SendNoise(9000);if(auto* Mode=GetWorld()->GetAuthGameMode<ARelayMode>()){Mode->Ambush(1,GetActorLocation());Mode->Ambush(1,GetActorLocation());}
	}else SendNoise(L.At==Tale::Tape?900:300);
	UE_LOG(LogTemp,Display,TEXT("TALE letter=%d learned"),ContractId-Tale::First);
	ForceNetUpdate();
}
