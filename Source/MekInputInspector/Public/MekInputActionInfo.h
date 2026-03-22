#pragma once

#include "CoreMinimal.h"
#include "MekPrivateAccessor.h"
#include "EnhancedPlayerInput.h"
#include "Misc/EngineVersionComparison.h"

class UInputAction;
class UInputMappingContext;
class UEnhancedInputLocalPlayerSubsystem;

// ---------------------------------------------------------------------------
// Private accessor for UEnhancedPlayerInput's applied mapping contexts.
//
// Epic does not expose the list of active mapping contexts publicly.
// We use the "template friend exploit" (see MekPrivateAccessor.h) to read
// the private member at runtime so the inspector can discover which
// UInputMappingContext / UInputAction pairs are currently in play.
//
// UE < 5.6:  AppliedInputContexts  — TMap<UInputMappingContext*, int32>
//            The value is the context priority (plain integer).
//
// UE >= 5.6: AppliedInputContextData — TMap<UInputMappingContext*, FAppliedInputContextData>
//            FAppliedInputContextData is a struct that wraps the priority
//            along with additional metadata added in 5.6.
//
// MekInputMappingContextMap is a typedef that resolves to the correct map
// type for the current engine version, so call-sites can be version-agnostic
// except when reading the priority value itself.
// ---------------------------------------------------------------------------
#if UE_VERSION_OLDER_THAN(5, 6, 0)
typedef TMap<TObjectPtr<const UInputMappingContext>, int32> MekInputMappingContextMap;
DEFINE_PRIVATE_ACCESSOR_VARIABLE(UEnhancedPlayerInput_MekAppliedInputContexts, UEnhancedPlayerInput, MekInputMappingContextMap, AppliedInputContexts);
#else
typedef TMap<TObjectPtr<const UInputMappingContext>, FAppliedInputContextData> MekInputMappingContextMap;
DEFINE_PRIVATE_ACCESSOR_VARIABLE(UEnhancedPlayerInput_MekAppliedInputContexts, UEnhancedPlayerInput, MekInputMappingContextMap, AppliedInputContextData);
#endif

// ---------------------------------------------------------------------------
// Tracks the injection state for a single UInputAction.
//
// The inspector UI lets the user "inject" input values into the Enhanced Input
// pipeline without a physical device.  Each action being injected keeps one of
// these structs to remember what value to feed on the next frame.
//
// For boolean actions:
//   bPressed — hold the action in the Triggered state every frame.
//   bRepeat  — pulse the action on/off at the repeat interval defined in
//              UMekInputInspectorSettings::RepeatPeriod.
//
// For axis actions (1D / 2D / 3D):
//   AxisValue.X/Y/Z — the value injected via InjectInputForAction each frame.
//
// HasPendingInjection() returns true when any of the above is non-zero,
// so the per-frame injection loop can cheaply skip idle actions.
//
// ApplyInjection() converts the stored state into an FInputActionValue of the
// correct type and calls UEnhancedInputLocalPlayerSubsystem::InjectInputForAction.
// ---------------------------------------------------------------------------
struct FMekInputInjectionState
{
	TObjectPtr<const UInputAction> Action = nullptr;

	FVector AxisValue = FVector::ZeroVector;

	bool bPressed = false;
	bool bRepeat = false;

	bool HasPendingInjection() const
	{
		return bPressed || bRepeat || !AxisValue.IsNearlyZero(KINDA_SMALL_NUMBER);
	}

	void Clear()
	{
		bPressed = false;
		bRepeat = false;
		AxisValue = FVector::ZeroVector;
	}

	void ApplyInjection(UEnhancedInputLocalPlayerSubsystem& Subsystem, bool bRepeatPulse);
};

// ---------------------------------------------------------------------------
// Groups all inspected actions under a single UInputMappingContext.
//
// SyncMappingContexts() in FMekInputWindow_Actions maintains an array of
// these, one per active mapping context.  Each entry caches:
//   - The context pointer and its priority (for sorting / display).
//   - A map of every UInputAction bound in that context to its injection state.
//
// The inspector UI iterates ContextStates to draw one collapsible section
// per mapping context, with a row for every action inside it.
// ---------------------------------------------------------------------------
struct FMekMappingContextState
{
	TObjectPtr<const UInputMappingContext> Context = nullptr;
	int32 Priority = 0;
	TMap<TObjectPtr<const UInputAction>, FMekInputInjectionState> ActionStates;
};
