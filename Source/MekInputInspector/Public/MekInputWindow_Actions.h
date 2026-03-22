#pragma once

#include "CoreMinimal.h"

#if WITH_MEK_INPUTINSPECTOR
#include "MekInputActionInfo.h"
#include "SlateIMWidgetBase.h"
#include "SlateIM.h"

class UEnhancedPlayerInput;
class UEnhancedInputLocalPlayerSubsystem;

class MEKINPUTINSPECTOR_API FMekInputWindow_Actions : public FSlateIMWindowBase
{
public:
	FMekInputWindow_Actions()
		: FSlateIMWindowBase(
			TEXT("Mek Input Actions"),
			FVector2f(800, 600),
			TEXT("MekInspector.ShowActions"),
			TEXT("Opens the Mek Input Actions debugger"))
	{}

	virtual void DrawWindow(float DeltaTime) override;

private:
	bool ResolveInputSubsystem();

	// Syncs the ContextStates array against the currently applied mapping contexts.
	// Uses a set-based single-pass algorithm. Only called on cooldown.
	void SyncMappingContexts();

	// Lightweight per-frame: only reads action values + injects.
	void InjectActiveActions();

	void DrawAxisRow(const FString& Label, double CurrentValue, double& InjectValue);

	// --- Cached pointers (re-resolved when stale) ---
	TWeakObjectPtr<UWorld> CachedWorld;
	TWeakObjectPtr<ULocalPlayer> CachedLocalPlayer;
	UEnhancedInputLocalPlayerSubsystem* CachedEnhancedInput = nullptr;
	UEnhancedPlayerInput* CachedPlayerInput = nullptr;

	// --- Mapping data ---
	TArray<FMekMappingContextState> ContextStates;

	// Pre-built header strings, rebuilt only when mappings change.
	TArray<FString> MappingHeaders;

	// --- Timing ---
	float RepeatTime = 0.0f;
	float MappingRefreshTimer = 0.0f;

	static constexpr float MappingRefreshInterval = 0.5f;
};
#endif
