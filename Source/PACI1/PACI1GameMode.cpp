// Copyright Epic Games, Inc. All Rights Reserved.

#include "PACI1GameMode.h"
#include "PACI1Character.h"
#include "UObject/ConstructorHelpers.h"

APACI1GameMode::APACI1GameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPerson/Blueprints/BP_FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

}
