// The badge as a thing: struck metal with enamel in it, on the left shoulder and on the pack of every courier, and on the chest of whatever took one.
#include "Relay.h"
#include "Badge.h"
void ARunner::OnRep_Crest(){Emblem=Badge::FBadge::Of(Crest);}
void ARunner::PinTick(){}
void ASentry::OnRep_Crest(){Emblem=Badge::FBadge::Of(Crest);}
