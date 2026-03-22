#pragma once

#include "CoreMinimal.h"

#if WITH_MEK_INPUTINSPECTOR
#include "MekInputActionInfo.h"
#include "SlateIMWidgetBase.h"
#include "SlateIM.h"
#include "Brushes/SlateColorBrush.h"

class UEnhancedPlayerInput;
class UEnhancedInputLocalPlayerSubsystem;
class ULocalPlayer;

// Visual gamepad widget rendered as a viewport overlay using SlateIM.
// Buttons/sticks are represented using SlateIM's widget API since
// SlateIM does not expose ImDrawList-style primitives.
class MEKINPUTINSPECTOR_API FMekInputWidget_Gamepad : public FSlateIMWidgetBase
{
public:
	FMekInputWidget_Gamepad()
		: FSlateIMWidgetBase(TEXT("Mek Gamepad"))
	{
	}

	void SetLocalPlayer(ULocalPlayer* InLocalPlayer);
	void Reset();

protected:
	virtual void DrawWidget(float DeltaTime) override;

private:
	// Called on cooldown, not every frame
	void TryRefreshActions();

	// Per-frame, but skips actions with no injection
	void InjectActiveActions();

	void DrawGamepadButton(const FKey& Key, const FString& Label);
	void DrawStickControl(const FString& Label, const FKey& Key2D, const FKey& KeyBool,
		bool& bInvertY, float& Sensitivity);

	// --- Cached pointers ---
	TWeakObjectPtr<ULocalPlayer> LocalPlayerCache;
	UEnhancedInputLocalPlayerSubsystem* CachedEnhancedInput = nullptr;
	UEnhancedPlayerInput* Input = nullptr;

	TMap<FKey, FMekInputInjectionState> Actions;
	float RepeatTime = 0.0f;

	// Refresh timer for action mapping discovery
	float ActionRefreshTimer = 0.0f;
	static constexpr float ActionRefreshInterval = 1.0f;

	// Number of frames to skip before first draw.
	// Gives the viewport slot time to finalize its geometry so
	// the anchored layout resolves against the correct rect.
	int32 WarmupFramesRemaining = 3;

	// Tracks whether the initial data (subsystem + action mappings)
	// was fully resolved in SetLocalPlayer. If not, we wait.
	bool bInitialDataReady = false;

	FSlateColorBrush BackgroundBrush = FSlateColorBrush(FLinearColor(0.02f, 0.02f, 0.02f, 0.85f));
	FSlateColorBrush SectionBrush = FSlateColorBrush(FLinearColor(0.06f, 0.06f, 0.06f, 0.9f));

	FDelegateHandle CleanupDelegate;
};
#endif
