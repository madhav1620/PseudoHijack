#include "World/PHDisguise.h"
#include "World/PHCharacter.h"
#include "World/PHInventory.h"
#include "World/PHInteractable.h"
#include "Components/StaticMeshComponent.h"

void APHCharacter::RefreshOutfit()
{
    if (auto* Bar = WaterBarrier.Get())
    {
        Bar->SetCollisionEnabled(Outfit.Escorted() ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
        Bar->SetVisibility(!Outfit.Escorted());
    }
}

bool APHCharacter::UseStation(UPHInteractable* Station)
{
    const FName Id = Station->Id;
    if (Id == TEXT("PersonalBag"))
    {
        if (Outfit.bApron)
        {
            Inventory->Notify(TEXT("Return the apron to Leela first"));
            return false;
        }
        const bool Seen=TravellerCanSee();
        Outfit.Change(Seen);
        Inventory->Notify(Seen ? TEXT("4D saw you change and is watching you") :
            Outfit.Recognises(EPHWitness::Traveller) ? TEXT("4D still recognises you") :
            TEXT("4D lost the dark shirt. Tara and Leela know your face."));
        Station->Prompt = FText::FromString(Outfit.bTee ? TEXT("Put on overshirt") : TEXT("Stow overshirt"));
    }
    else if (Id == TEXT("Leela"))
    {
        if (GetActorLocation().Y >= 115)
        {
            Inventory->Notify(TEXT("Step back into the aisle first"));
            return false;
        }
        Outfit.VisitLeela();
        Station->Prompt = FText::FromString(Outfit.bApron ? TEXT("Leela / Return apron") : TEXT("Leela / Carry water"));
        Inventory->Notify(Outfit.bApron ? TEXT("Leela recognises you. Follow the blue line with her group.") :
            TEXT("Apron returned. Joseph can speak privately."));
        RefreshOutfit();
    }
    else if (Id == TEXT("Crossing"))
    {
        Inventory->Notify(Outfit.Escorted() ? TEXT("Walk across with Leela's group") :
            TEXT("Crossing closed. Ask Leela at the blue water station."));
        return Outfit.Escorted();
    }
    else if (Id == TEXT("Joseph"))
    {
        Inventory->Notify(Outfit.CanMeetJoseph() ? TEXT("Joseph can speak privately") :
            TEXT("Joseph waits. Return the apron to Leela."));
        return Outfit.CanMeetJoseph();
    }
    else return false;
    return true;
}
