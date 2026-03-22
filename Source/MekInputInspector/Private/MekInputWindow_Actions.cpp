#include "MekInputWindow_Actions.h"

#if WITH_MEK_INPUTINSPECTOR
#include "MekInputInspectorSettings.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Misc/EngineVersionComparison.h"
#include "Styling/SlateStyle.h"
#include "Styling/CoreStyle.h"

// --------------------------------------------------------------------------
bool FMekInputWindow_Actions::ResolveInputSubsystem()
{
	// Re-resolve only when the cached world or player become stale.
	if (CachedWorld.IsValid() && CachedLocalPlayer.IsValid() &&
		CachedEnhancedInput && CachedPlayerInput)
	{
		return true;
	}

	CachedWorld = nullptr;
	CachedLocalPlayer = nullptr;
	CachedEnhancedInput = nullptr;
	CachedPlayerInput = nullptr;

	if (!GEngine)
		return false;


	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
		{
			World = Context.World();
			break;
		}
	}

	if (!World)
		return false;

	ULocalPlayer* LocalPlayer = World->GetFirstLocalPlayerFromController();
	if (!LocalPlayer)
		return false;

	UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Sub)
		return false;

	UEnhancedPlayerInput* PlayerInput = Sub->GetPlayerInput();
	if (!PlayerInput)
		return false;

	CachedWorld = World;
	CachedLocalPlayer = LocalPlayer;
	CachedEnhancedInput = Sub;
	CachedPlayerInput = PlayerInput;
	return true;
}

// --------------------------------------------------------------------------
void FMekInputWindow_Actions::SyncMappingContexts()
{
	// Read the currently applied mapping contexts via private accessor.
	const MekInputMappingContextMap& Applied = PRIVATE_ACCESS_PTR(CachedPlayerInput, UEnhancedPlayerInput_MekAppliedInputContexts);

	// Build a set of currently applied contexts for O(1) lookup.
	TSet<const UInputMappingContext*> AppliedSet;
	AppliedSet.Reserve(Applied.Num());
	for (auto& kv : Applied)
	{
		AppliedSet.Add(kv.Key);
	}

	// Single pass over existing states: remove stale, mark seen by removing from set.
	bool bChanged = false;
	for (int32 i = ContextStates.Num() - 1; i >= 0; --i)
	{
		if (AppliedSet.Remove(ContextStates[i].Context))
		{
			// Still applied — update priority in case it changed
#if UE_VERSION_OLDER_THAN(5, 6, 0)
			ContextStates[i].Priority = Applied[ContextStates[i].Context];
#else
			ContextStates[i].Priority = Applied[ContextStates[i].Context].Priority;
#endif
		}
		else
		{
			// No longer applied — remove
			ContextStates.RemoveAt(i);
			bChanged = true;
		}
	}

	// Remaining entries in AppliedSet are new contexts.
	for (const UInputMappingContext* NewContext : AppliedSet)
	{
		bChanged = true;
		FMekMappingContextState& State = ContextStates.AddDefaulted_GetRef();
		State.Context = NewContext;

#if UE_VERSION_OLDER_THAN(5, 6, 0)
		State.Priority = Applied[NewContext];
#else
		State.Priority = Applied[NewContext].Priority;
#endif

		for (const FEnhancedActionKeyMapping& Mapping : NewContext->GetMappings())
		{
			if (!Mapping.Action) continue;
			if (State.ActionStates.Contains(Mapping.Action)) continue;

			FMekInputInjectionState& InjState = State.ActionStates.Add(Mapping.Action);
			InjState.Action = Mapping.Action;
		}
	}

	if (bChanged)
	{
		ContextStates.Sort([](const FMekMappingContextState& A, const FMekMappingContextState& B)
		{
			return A.Priority < B.Priority;
		});

		// Rebuild header strings once
		MappingHeaders.SetNum(ContextStates.Num());
		for (int32 i = 0; i < ContextStates.Num(); i++)
		{
			MappingHeaders[i] = FString::Printf(TEXT("%s [Priority: %d]"),
			                                    *ContextStates[i].Context->GetName(), ContextStates[i].Priority);
		}
	}
}

// --------------------------------------------------------------------------
void FMekInputWindow_Actions::InjectActiveActions()
{
	const UMekInputInspectorSettings* Settings = GetDefault<UMekInputInspectorSettings>();

	bool IsTimeToRepeat = false;
	float WorldTime = CachedWorld->GetTimeSeconds();
	if (RepeatTime < WorldTime)
	{
		RepeatTime = WorldTime + Settings->RepeatPeriod;
		IsTimeToRepeat = true;
	}

	for (FMekMappingContextState& ContextState : ContextStates)
	{
		for (auto& ActionEntry : ContextState.ActionStates)
		{
			FMekInputInjectionState& State = ActionEntry.Value;
			if (!State.HasPendingInjection()) continue;
			State.ApplyInjection(*CachedEnhancedInput, IsTimeToRepeat);
		}
	}
}

// --------------------------------------------------------------------------
void FMekInputWindow_Actions::DrawAxisRow(const FString& Label, double CurrentValue, double& InjectValue)
{
	if (SlateIM::NextTableCell())
	{
		SlateIM::Text(*Label);
	}

	if (SlateIM::NextTableCell())
	{
		FString ValueStr = FString::Printf(TEXT("%.2f"), CurrentValue);
		FLinearColor Color = FMath::Abs(CurrentValue) > 0.01f ? FLinearColor::Green : FLinearColor(0.4f, 0.4f, 0.4f);
		SlateIM::Text(*ValueStr, FSlateColor(Color));
	}

	if (SlateIM::NextTableCell())
	{
		SlateIM::MinWidth(350.f);
		SlateIM::SpinBox(InjectValue, -1.0f, 1.0f);
	}
}

// --------------------------------------------------------------------------
void FMekInputWindow_Actions::DrawWindow(float DeltaTime)
{
	SCOPED_NAMED_EVENT_TEXT("FMekInputWindow_Actions::DrawWindow", FColorList::Goldenrod);

	// Resolve cached pointers (cheap when valid, re-resolves on stale)
	if (!ResolveInputSubsystem())
	{
		SlateIM::Text(TEXT("No active Enhanced Input subsystem."), FLinearColor(0.5f, 0.5f, 0.5f));
		return;
	}

	// 
	// 
	// 0
	// 0+
	// Sync mapping contexts on cooldown, not every frame
	MappingRefreshTimer -= DeltaTime;
	if (MappingRefreshTimer <= 0.0f)
	{
		MappingRefreshTimer = MappingRefreshInterval;
		SyncMappingContexts();
	}

	// 3. Inject only actions that are actually being injected (per-frame, lightweight)
	InjectActiveActions();

	// 4. Draw UI
	// --- Options bar ---
	SlateIM::BeginHorizontalStack();
	{
		if (SlateIM::Button(TEXT("Reset All")))
		{
			for (FMekMappingContextState& ContextState : ContextStates)
			{
				for (auto& ActionEntry : ContextState.ActionStates)
				{
					ActionEntry.Value.Clear();
				}
			}
		}

		SlateIM::Spacer(FVector2D(10.f, 0.f));

		if (SlateIM::Button(TEXT("Refresh Now")))
		{
			MappingRefreshTimer = 0.0f;
		}
	}
	SlateIM::EndHorizontalStack();

	SlateIM::Spacer(FVector2D(0.f, 5.f));

	// --- Draw mappings ---
	SlateIM::HAlign(HAlign_Fill);
	SlateIM::VAlign(VAlign_Fill);
	SlateIM::BeginScrollBox();

	static FTextBlockStyle HeaderStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("ProjectBrowser.VersionOverlayText");

	for (int32 Idx = 0; Idx < ContextStates.Num(); Idx++)
	{
		FMekMappingContextState& ContextState = ContextStates[Idx];
		if (!IsValid(ContextState.Context))
			continue;

		// Header (pre-built string)
		if (MappingHeaders.IsValidIndex(Idx))
		{
			SlateIM::HAlign(HAlign_Fill);
			SlateIM::Text(*MappingHeaders[Idx], FSlateColor(FLinearColor(0.8f, 0.9f, 1.0f)), &HeaderStyle);
		}

		SlateIM::Spacer(FVector2D(0.f, 3.f));

		// Actions table
		SlateIM::Fill();
		SlateIM::BeginTable();
		SlateIM::InitialTableColumnWidth(200.f);
		SlateIM::AddTableColumn(TEXT("Action"));
		SlateIM::AddTableColumn(TEXT("Current"));
		SlateIM::AddTableColumn(TEXT("Inject"));

		for (auto& ActionEntry : ContextState.ActionStates)
		{
			FMekInputInjectionState& State = ActionEntry.Value;
			if (!State.Action)
				continue;

			// Action name – GetName() returns a cached FString internally, cheap
			const FString& ActionName = State.Action->GetName();

			// Reading current value is a simple map lookup in PlayerInput, this is fine per-frame
			FInputActionValue ActionValue = CachedPlayerInput->GetActionValue(State.Action);

			switch (State.Action->ValueType)
			{
			case EInputActionValueType::Boolean:
				{
					if (SlateIM::NextTableCell())
					{
						SlateIM::Text(*ActionName);
					}

					if (SlateIM::NextTableCell())
					{
						bool CurrentVal = ActionValue.Get<bool>();
						FLinearColor Indicator = CurrentVal ? FLinearColor::Green : FLinearColor(0.4f, 0.4f, 0.4f);
						SlateIM::Text(CurrentVal ? TEXT("[ON]") : TEXT("[OFF]"), FSlateColor(Indicator));
					}

					if (SlateIM::NextTableCell())
					{
						SlateIM::Padding(FMargin(5, 0));
						SlateIM::Fill();
						SlateIM::VAlign(VAlign_Center);
						SlateIM::BeginHorizontalStack();

						FString PressLabel = State.bRepeat ? TEXT("Repeat") : State.bPressed ? TEXT("Pressed") : TEXT("Press");
						if (SlateIM::Button(*PressLabel))
						{
							State.bPressed = !State.bPressed;
							State.bRepeat = false;
						}

						SlateIM::Spacer(FVector2D(10.f, 0.f));
						SlateIM::CheckBox(TEXT("Rpt"), State.bRepeat);

						SlateIM::EndHorizontalStack();
					}
					break;
				}

			case EInputActionValueType::Axis1D:
				{
					DrawAxisRow(ActionName, ActionValue.Get<float>(), State.AxisValue.X);
					break;
				}

			case EInputActionValueType::Axis2D:
				{
					FVector2D Val = ActionValue.Get<FVector2D>();
					DrawAxisRow(ActionName + TEXT(" X"), Val.X, State.AxisValue.X);
					DrawAxisRow(ActionName + TEXT(" Y"), Val.Y, State.AxisValue.Y);
					break;
				}

			case EInputActionValueType::Axis3D:
				{
					FVector Val = ActionValue.Get<FVector>();
					DrawAxisRow(ActionName + TEXT(" X"), Val.X, State.AxisValue.X);
					DrawAxisRow(ActionName + TEXT(" Y"), Val.Y, State.AxisValue.Y);
					DrawAxisRow(ActionName + TEXT(" Z"), Val.Z, State.AxisValue.Z);
					break;
				}
			}
		}

		SlateIM::EndTable();
		SlateIM::Spacer(FVector2D(0.f, 8.f));
	}

	SlateIM::EndScrollBox();
}

#endif
