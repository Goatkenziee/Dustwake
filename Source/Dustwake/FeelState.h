#pragma once
// Per-courier movement history. No static state shared by squadmates.
struct FDWStride {
    FVector LastPos=FVector::ZeroVector;
    FVector Velocity=FVector::ZeroVector;
    bool Walking=false,Set=false,Air=false,WasLow=false,Attaching=false;
    float Camera=-1,CameraSide=1,Boom=1,Dash=0,SideSpeed=0,AimSpeed=0,FollowZ=0,ViewSpeed=0,ViewAim=0;
    FVector ShotEye=FVector::ZeroVector;
    bool BodyShown=false,CameraActive=false;
    float Impulse=0,ImpulseRate=0,YawJolt=0,YawRate=0,Blowback=0;
    float Breath=0,Energy=0,FootAge=1,Brake=0,Load=0,Turn=0,Low=0,StepOff=0;
    float ClipTime=0,ClipSeat=0,ReloadAge=0,Stance=0,GroundZ=0;
    int Cycle=0,Variant=0,Gust=0; float AirClock=0;
    // Where the gun ended up in courier space once both arms could reach it, and the left hand in gun space.
    FTransform Gun=FTransform::Identity,Left=FTransform::Identity,Right=FTransform::Identity;
    FQuat ClipTurn=FQuat::Identity;
    float Raise=0,Rest=0,Tend=0,Layer=0,Hold=0,Firm=1,Loft=0; // at the eye, low across the body, patching up, arms in the rifle stance, seconds it stays up after a shot
    float Quake=0; // something very heavy just put its foot down
    FVector2D Blow=FVector2D::ZeroVector,BlowRate=FVector2D::ZeroVector;float Reel=0,ReelRate=0; // a hit throws the view, in degrees: aside, up, and its tilt
    float Haul=0,Dust=0,Scrape=0;bool Climbing=false; // over an edge; when a slide kicks up the next dust, and scrapes again
    float Climb=0,Swerve=0; // recoil that has been fired but has not reached the view yet, up and to the side
    FVector2D Weave=FVector2D::ZeroVector; // how far breath and steps move the sights just now, in degrees
    FRotator LensTurn=FRotator::ZeroRotator;
    float Drop=0,Slump=0,SlumpRate=0;                                            // the way down that has just ended, and how far the knees still give
    float Shove=0,ShoveRate=0;                                                   // the arm with the winch, in cm along its chain: thrown back by the shot, torn ahead when the claw bites
    float LensGain=1;
    FTransform Forearm=FTransform::Identity; // the left one, as its owner sees it
};
