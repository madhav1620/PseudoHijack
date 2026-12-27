#pragma once
// Drawing helper for the Flight 417 resource pack. Works inside AHUD::DrawHUD with the existing Canvas code.
// Coordinates are 1920x1080 design pixels, exactly as in Screens/layout.json.
#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

class UCanvas;
class UTexture2D;

namespace PHUi
{
    enum class EFont : uint8 { MenuLight, MenuRegular, MenuMedium, MenuSemiBold, Hud, HudSemiBold, HudBold, Hand };
    enum class EAlign : uint8 { Left, Centre, Right };

    inline const FLinearColor White(1,1,1,1);
    inline const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(0xff17212b));
    inline const FLinearColor Quiet=FLinearColor::FromSRGBColor(FColor(0xff5f6e7a));
    inline const FLinearColor Mist=FLinearColor::FromSRGBColor(FColor(0xffb9c4cb));
    inline const FLinearColor Monsoon=FLinearColor::FromSRGBColor(FColor(0xff12507f));
    inline const FLinearColor Sky=FLinearColor::FromSRGBColor(FColor(0xff8fc3da));
    inline const FLinearColor Amber=FLinearColor::FromSRGBColor(FColor(0xffe7a93c));
    inline const FLinearColor Clear=FLinearColor::FromSRGBColor(FColor(0xff6fe0c0));
    inline const FLinearColor Alert=FLinearColor::FromSRGBColor(FColor(0xffe0392f));

    // Loaded once and kept. Folder is UI, Backgrounds or Documents under /Game/PHPack.
    UTexture2D* Texture(const TCHAR* Name,const TCHAR* Folder=TEXT("UI"));

    struct FPen
    {
        explicit FPen(UCanvas* InCanvas);
        // Full-screen image that covers the viewport at any aspect ratio.
        void Cover(const TCHAR* Name,const TCHAR* Folder=TEXT("Backgrounds"),FLinearColor Tint=White) const;
        void Image(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint=White,float Degrees=0) const;
        // Fill the box and trim the overflow, like object-fit: cover.
        void Crop(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint=White) const;
        // Stretch without distorting corners. Margins come from UI/nine_slice.json.
        void Panel(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint=White) const;
        void Rect(float X,float Y,float W,float H,FLinearColor Tint) const;
        // Size is pixel height at 1080p. Shrinks to MaxWidth when needed. Returns the drawn width.
        float Text(const FString& Line,float X,float Y,float Size,FLinearColor Tint=White,EFont Font=EFont::Hud,
            EAlign Align=EAlign::Left,float MaxWidth=0,bool Shadow=false) const;
        float Measure(const FString& Line,float Size,EFont Font) const;
        TArray<FString> Wrap(const FString& Text,float Size,EFont Font,float MaxWidth) const;
        // Key art + pad art + label, e.g. Prompt("E","X","Open the trolley",...). Returns the next X.
        float Prompt(const TCHAR* Key,const TCHAR* Pad,const FString& Label,float X,float Y,FLinearColor Tint=White) const;
        float PromptWidth(const TCHAR* Key,const TCHAR* Pad,const FString& Label) const;
        // Square crop of a floor plan centred on a map pixel. Zoom is screen design px per map px.
        void Minimap(const TCHAR* Plan,FVector2D Centre,float X,float Y,float Side,float Zoom=.42f) const;

        UCanvas* Canvas;
        float S;      // design px to screen px
        float Width;  // viewport width in design px, 1920 at 16:9
        float Height; // viewport height in design px
    };

    // World to floor-plan pixels. Room chapters are 0, 1, 5, 7 and 8. Any other chapter is the cabin.
    const TCHAR* PlanName(int32 Chapter);
    FVector2D PlanSize(int32 Chapter);
    FVector2D ToPlan(int32 Chapter,const FVector& World);
}
