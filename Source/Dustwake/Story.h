#pragma once
#include "CoreMinimal.h"
// The story of Saint Cecilia. Somebody who signs with C sends typed letters, and every letter is an errand. They come one after the other and
// each can be done in any run. What one has to look at stands in the building anyway: Site::Tales, written by the level tool (marks.inl, TALES).
namespace Tale {
enum EGoal:uint8{Carry,Read,Fetch,Soul,Bell,Play,Nine};         // three things home, look at something, bring something, carry somebody out, silence a walking bell, play the organ, all nine home
enum EPlace:uint8{Chart,Plates,Card,Projector,Book,Board,Tape,Organ,Places,Nowhere=255};
struct FChapter{
	const TCHAR* Name;                                          // its heading in the book of letters
	const TCHAR* Letter;                                        // what C. asks for
	const TCHAR* Task;                                          // the same in one line, for the screen
	EGoal Goal;EPlace At;float Hold;                            // what has to happen, where, and for how many seconds the hand has to stay on it
	const TCHAR* Verb;const TCHAR* Thing;                       // the line under the crosshair
	const TCHAR* Found;                                         // what stands there
	const TCHAR* Wire;                                          // what C. types back at once
	const TCHAR* After;                                         // the letter that comes when it is done
	int32 Pays;
};
inline constexpr int32 First=10,Count=12;                       // First: the number of the first letter as a contract. 0 to 7 are the old ones
const FChapter& Of(int32 Contract);
inline bool Is(int32 Contract){return Contract>=First&&Contract<First+Count;}
bool Keeps(int32 Contract);                                     // what one has read one knows, even if one does not come back
// What goes in with somebody: the next letter, and when all are answered an ordinary contract, another one every time.
int32 Next(int32 Chapter,int32 Runs);
// One line for a room, said once in a lifetime. Index: the bit in the profile.
struct FSaying{const TCHAR* Room;const TCHAR* Line;};
int32 Saying(const TCHAR* Room);
const TCHAR* Line(int32 Index);
int32 Sayings();
// After the last letter.
extern const TCHAR* Asks;extern const TCHAR* Opened;
}
