// Written by Art/Milestone1/forged.py from the data sheets of the workshop. Change the gun, not this table.
static const FPart TimmyParts[]={
    {TEXT("Body"),FVector(0,0,0),FQuat(0,0,0,1),FVector(1,0,0),0.000f,0.00f},
    {TEXT("Mag"),FVector(16.6,0,1.6),FQuat(0,0,0,1),FVector(0,0,-1),14.000f,0.00f},
    {TEXT("Bolt"),FVector(14.3,0,6.4),FQuat(0,0,0,1),FVector(-1,0,0),5.800f,0.00f},
    {TEXT("Trigger"),FVector(5,0,3.4),FQuat(0,0,0,1),FVector(0,1,0),0.000f,11.00f},
    {TEXT("Selector"),FVector(-1.6,-2.18,5.55),FQuat(0,0,0,1),FVector(0,1,0),0.000f,70.00f},
    {TEXT("Witness"),FVector(-4.6016,0,7.3961),FQuat(0,-.282,0,.9594),FVector(1,0,0),4.050f,0.00f},
    {TEXT("Glass"),FVector(0,0,0),FQuat(0,0,0,1),FVector(1,0,0),0.000f,0.00f}};
static const FPart OxideParts[]={
    {TEXT("Body"),FVector(0,0,0),FQuat(0,0,0,1),FVector(1,0,0),0.000f,0.00f},
    {TEXT("Mag"),FVector(16.6,0,1.6),FQuat(0,0,0,1),FVector(0,0,-1),14.000f,0.00f},
    {TEXT("Bolt"),FVector(14.3,0,6.4),FQuat(0,0,0,1),FVector(-1,0,0),5.800f,0.00f},
    {TEXT("Trigger"),FVector(5,0,3.4),FQuat(0,0,0,1),FVector(0,1,0),0.000f,11.00f},
    {TEXT("Selector"),FVector(-1.6,-2.2,5.55),FQuat(0,0,0,1),FVector(0,1,0),0.000f,70.00f},
    {TEXT("Vents"),FVector(38.75,-1.9861,8.3258),FQuat(.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Vents"),FVector(42.7,-1.9861,8.3258),FQuat(.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Vents"),FVector(46.65,-1.9861,8.3258),FQuat(.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Vents"),FVector(38.75,1.9861,8.3258),FQuat(-.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Vents"),FVector(42.7,1.9861,8.3258),FQuat(-.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Vents"),FVector(46.65,1.9861,8.3258),FQuat(-.4051,0,0,.9143),FVector(0,-1,0),0.000f,62.00f},
    {TEXT("Witness"),FVector(-3.8284,0,8.2401),FQuat(0,-.2051,0,.9787),FVector(1,0,0),5.050f,0.00f},
    {TEXT("Glass"),FVector(0,0,0),FQuat(0,0,0,1),FVector(1,0,0),0.000f,0.00f}};
static const FSet Sets[]={
    {TEXT("Timmy"),FLinearColor(1.000f,0.400f,0.070f),FVector(13.8,2.3,6.7),FVector(-.222,.889,.4),FVector(14.05,3.85,7.63),TimmyParts,7},
    {TEXT("Oxide"),FLinearColor(0.100f,1.000f,0.360f),FVector(13.8,2.3,6.7),FVector(-.222,.889,.4),FVector(14.05,3.85,7.63),OxideParts,13}};
