// The nursery tune of the Vielle, three beats to the bar. Note counts the VielleNote takes. It is our own.
#pragma once

struct Beat{int Note,Length;};
constexpr int Steps[14]={0,1,3,5,6,7,8,10,11,12,13,15,17,18}; // the fourteen notes, in semitones above D4
constexpr Beat Tune[]={
    {0,1},{5,1},{2,1}, {3,2},{1,1}, {2,1},{3,1},{1,1}, {0,3},   // it asks
    {0,1},{5,1},{2,1}, {6,2},{3,1}, {5,1},{6,1},{4,1}, {5,3},   // it asks again, higher
    {9,1},{9,1},{7,1}, {8,2},{5,1}, {7,1},{7,1},{6,1}, {5,3},   // something is wrong with the second bar
    {0,1},{5,1},{2,1}, {3,2},{1,1}, {4,2},{1,1}, {0,3}};        // and it goes home
