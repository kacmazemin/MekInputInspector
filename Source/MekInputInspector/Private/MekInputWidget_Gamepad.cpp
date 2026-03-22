#include "MekInputWidget_Gamepad.h"

#if WITH_MEK_INPUTINSPECTOR
#include "MekInputInspectorSettings.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Styling/CoreStyle.h"

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::SetLocalPlayer(ULocalPlayer* InLocalPlayer)
{
	LocalPlayerCache = InLocalPlayer;

	// Initialize all gamepad key slots once
	Actions.FindOrAdd(EKeys::Gamepad_Left2D);
	Actions.FindOrAdd(EKeys::Gamepad_LeftX);
	Actions.FindOrAdd(EKeys::Gamepad_LeftY);
	Actions.FindOrAdd(EKeys::Gamepad_Right2D);
	Actions.FindOrAdd(EKeys::Gamepad_RightX);
	Actions.FindOrAdd(EKeys::Gamepad_RightY);
	Actions.FindOrAdd(EKeys::Gamepad_LeftTriggerAxis);
	Actions.FindOrAdd(EKeys::Gamepad_RightTriggerAxis);
	Actions.FindOrAdd(EKeys::Gamepad_LeftThumbstick);
	Actions.FindOrAdd(EKeys::Gamepad_RightThumbstick);
	Actions.FindOrAdd(EKeys::Gamepad_Special_Left);
	Actions.FindOrAdd(EKeys::Gamepad_Special_Right);
	Actions.FindOrAdd(EKeys::Gamepad_FaceButton_Bottom);
	Actions.FindOrAdd(EKeys::Gamepad_FaceButton_Right);
	Actions.FindOrAdd(EKeys::Gamepad_FaceButton_Left);
	Actions.FindOrAdd(EKeys::Gamepad_FaceButton_Top);
	Actions.FindOrAdd(EKeys::Gamepad_LeftShoulder);
	Actions.FindOrAdd(EKeys::Gamepad_RightShoulder);
	Actions.FindOrAdd(EKeys::Gamepad_LeftTrigger);
	Actions.FindOrAdd(EKeys::Gamepad_RightTrigger);
	Actions.FindOrAdd(EKeys::Gamepad_DPad_Up);
	Actions.FindOrAdd(EKeys::Gamepad_DPad_Down);
	Actions.FindOrAdd(EKeys::Gamepad_DPad_Right);
	Actions.FindOrAdd(EKeys::Gamepad_DPad_Left);

	// Eagerly resolve the full chain so the first DrawWidget has all data.
	// This prevents content from shifting across the first few frames.
	CachedEnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(InLocalPlayer);
	if (CachedEnhancedInput)
	{
		Input = CachedEnhancedInput->GetPlayerInput();
	}
	if (Input)
	{
		TryRefreshActions();
	}
	bInitialDataReady = (Input != nullptr);

	// Let the viewport slot geometry settle before we start drawing.
	WarmupFramesRemaining = 3;

	CleanupDelegate = InLocalPlayer->GetGameInstance()->OnLocalPlayerRemovedEvent.AddLambda([this](ULocalPlayer*)
	{
		Reset();
	});
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::Reset()
{
	if (LocalPlayerCache.IsValid() && LocalPlayerCache->GetGameInstance())
	{
		LocalPlayerCache->GetGameInstance()->OnLocalPlayerRemovedEvent.Remove(CleanupDelegate);
	}
	Actions.Empty();
	Input = nullptr;
	CachedEnhancedInput = nullptr;
	LocalPlayerCache = nullptr;
	bInitialDataReady = false;
	WarmupFramesRemaining = 3;
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::TryRefreshActions()
{
	if (!Input) return;

	const MekInputMappingContextMap* Applied = &PRIVATE_ACCESS_PTR(Input, UEnhancedPlayerInput_MekAppliedInputContexts);
	if (!Applied || Applied->Num() == 0) return;

	for (auto& kv : *Applied)
	{
		for (const FEnhancedActionKeyMapping& Mapping : kv.Key->GetMappings())
		{
			if (Mapping.Action != nullptr)
			{
				FMekInputInjectionState& State = Actions.FindOrAdd(Mapping.Key);
				State.Action = Mapping.Action;
			}
		}
	}
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::InjectActiveActions()
{
	if (!CachedEnhancedInput) return;

	UWorld* World = LocalPlayerCache.IsValid() ? LocalPlayerCache->GetWorld() : nullptr;
	if (!World) return;

	const UMekInputInspectorSettings* Settings = GetDefault<UMekInputInspectorSettings>();

	bool IsTimeToRepeat = false;
	const float WorldTime = World->GetTimeSeconds();
	if (RepeatTime < WorldTime)
	{
		RepeatTime = WorldTime + Settings->RepeatPeriod;
		IsTimeToRepeat = true;
	}

	for (auto& Entry : Actions)
	{
		FMekInputInjectionState& State = Entry.Value;
		if (!State.HasPendingInjection()) continue;
		State.ApplyInjection(*CachedEnhancedInput, IsTimeToRepeat);
	}
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::DrawGamepadButton(const FKey& Key, const FString& Label)
{
	FMekInputInjectionState* State = Actions.Find(Key);

	bool IsPressed = false;
	if (State && State->Action && Input)
	{
		IsPressed = Input->GetActionValue(State->Action).Get<bool>();
	}
	else if (Input)
	{
		IsPressed = Input->GetKeyValue(Key) > 0.0f;
	}

	bool IsInjecting = State && (State->bPressed || State->bRepeat);

	// Label reflects state
	FString DisplayLabel = Label;
	if (IsInjecting)
	{
		DisplayLabel = TEXT("*") + Label;
	}

	if (SlateIM::Button(*DisplayLabel))
	{
		if (State)
		{
			if (State->bRepeat)
			{
				State->bRepeat = false;
			}
			else
			{
				State->bPressed = !State->bPressed;
			}

			if (State->Action && Input)
			{
				Input->InjectInputForAction(State->Action, FInputActionValue(State->bPressed), {}, {});
			}
		}
	}
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::DrawStickControl(const FString& Label, const FKey& Key2D, const FKey& KeyBool,
	bool& bInvertY, float& Sensitivity)
{
	FMekInputInjectionState* State2D = Actions.Find(Key2D);
	FMekInputInjectionState* StateBool = Actions.Find(KeyBool);

	// Read current stick values (simple map lookup, cheap)
	FVector Value = FVector::ZeroVector;
	if (Input)
	{
		Value = Input->GetRawVectorKeyValue(Key2D);
		if (State2D && State2D->Action)
		{
			Value = Input->GetActionValue(State2D->Action).Get<FVector>();
		}
	}
	Value.X = FMath::Clamp(Value.X, -1.0f, 1.0f);
	Value.Y = FMath::Clamp(Value.Y, -1.0f, 1.0f);

	SlateIM::BeginVerticalStack();
	SlateIM::Padding(FMargin(4));

	static FTextBlockStyle BoldStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("HardwareTargets.Strong");
	SlateIM::Text(*Label, FSlateColor(FLinearColor::White), &BoldStyle);

	// Current value display
	FString ValueStr = FString::Printf(TEXT("X: %.2f  Y: %.2f"), Value.X, Value.Y);
	bool bHasValue = FMath::Abs(Value.X) > 0.01f || FMath::Abs(Value.Y) > 0.01f;
	SlateIM::Text(*ValueStr, FSlateColor(bHasValue ? FLinearColor::Green : FLinearColor(0.4f, 0.4f, 0.4f)));

	// Click button
	bool bIsPressed = Input ? Input->GetKeyValue(KeyBool) > 0.0f : false;
	FString ClickLabel = bIsPressed ? TEXT("[CLICKED]") : TEXT("Click");
	if (SlateIM::Button(*ClickLabel))
	{
		if (StateBool)
		{
			if (StateBool->bRepeat)
				StateBool->bRepeat = false;
			else
				StateBool->bPressed = !StateBool->bPressed;
		}
	}

	// Inject X/Y
	if (State2D)
	{
		SlateIM::BeginHorizontalStack();
		SlateIM::Text(TEXT("X:"));
		SlateIM::MinWidth(80.f);
		SlateIM::SpinBox(State2D->AxisValue.X, -1.0f, 1.0f);
		SlateIM::EndHorizontalStack();

		SlateIM::BeginHorizontalStack();
		SlateIM::Text(TEXT("Y:"));
		SlateIM::MinWidth(80.f);
		SlateIM::SpinBox(State2D->AxisValue.Y, -1.0f, 1.0f);
		SlateIM::EndHorizontalStack();
	}

	SlateIM::CheckBox(TEXT("Invert Y"), bInvertY);

	SlateIM::EndVerticalStack();
}

// --------------------------------------------------------------------------
void FMekInputWidget_Gamepad::DrawWidget(float DeltaTime)
{
	if (!LocalPlayerCache.IsValid()) return;

	// Skip the first few frames so the viewport slot can finalize its
	// geometry. Drawing into an unsettled slot produces anchor jitter.
	if (WarmupFramesRemaining > 0)
	{
		--WarmupFramesRemaining;
		return;
	}

	// Re-resolve subsystem if stale (player controller respawn, etc.)
	if (!Input || !CachedEnhancedInput)
	{
		CachedEnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayerCache.Get());
		if (!CachedEnhancedInput) return;
		Input = CachedEnhancedInput->GetPlayerInput();
		if (!Input) return;

		// First time we got valid pointers after being stale — do an
		// immediate action refresh so we don't draw an empty frame.
		if (!bInitialDataReady)
		{
			TryRefreshActions();
			bInitialDataReady = true;
		}
	}

	// Refresh action→key mappings on cooldown (private accessor is expensive)
	ActionRefreshTimer -= DeltaTime;
	if (ActionRefreshTimer <= 0.0f)
	{
		ActionRefreshTimer = ActionRefreshInterval;
		TryRefreshActions();
	}

	// Per-frame injection (only for actions that are actually injecting)
	InjectActiveActions();

	// --- Draw UI ---
	UMekInputInspectorSettings* Settings = GetMutableDefault<UMekInputInspectorSettings>();

	// Build layout fresh each frame so anchors resolve against the current viewport size.
	// Storing this as a member and reusing it causes the first frame(s) to lay out
	// against a stale/zero viewport rect — only "fixing" after a manual resize.
	SlateIM::FViewportRootLayout WidgetLayout;
	WidgetLayout.Anchors = FAnchors(0.98f, 0.5f);
	WidgetLayout.Alignment = FVector2f(1.f, 0.5f);
	WidgetLayout.Size = FVector2f(380.f, 500.f);
	WidgetLayout.ZOrder = 0;

	if (SlateIM::BeginViewportRoot("MekGamepad", LocalPlayerCache.Get(), WidgetLayout))
	{
		SlateIM::BeginBorder(&BackgroundBrush);
		SlateIM::Padding(FMargin(6));

		static FTextBlockStyle TitleStyle = FCoreStyle::Get().GetWidgetStyle<FTextBlockStyle>("ProjectBrowser.VersionOverlayText");
		SlateIM::Text(TEXT("Gamepad"), FSlateColor(FLinearColor(1.0f, 0.8f, 0.2f)), &TitleStyle);
		SlateIM::Spacer(FVector2D(0.f, 4.f));

		SlateIM::BeginScrollBox();

		// === Triggers & Bumpers ===
		SlateIM::BeginBorder(&SectionBrush);
		SlateIM::Padding(FMargin(4));
		SlateIM::Text(TEXT("Shoulders & Triggers"), FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
		SlateIM::Spacer(FVector2D(0.f, 2.f));
		SlateIM::BeginHorizontalStack();
		{
			SlateIM::BeginVerticalStack();
			DrawGamepadButton(EKeys::Gamepad_LeftShoulder, TEXT("LB"));
			DrawGamepadButton(EKeys::Gamepad_LeftTriggerAxis, TEXT("LT"));
			SlateIM::EndVerticalStack();

			SlateIM::Spacer(FVector2D(30.f, 0.f));

			SlateIM::BeginVerticalStack();
			DrawGamepadButton(EKeys::Gamepad_RightShoulder, TEXT("RB"));
			DrawGamepadButton(EKeys::Gamepad_RightTriggerAxis, TEXT("RT"));
			SlateIM::EndVerticalStack();
		}
		SlateIM::EndHorizontalStack();
		SlateIM::EndBorder();
		SlateIM::Spacer(FVector2D(0.f, 4.f));

		// === D-Pad & Face Buttons ===
		SlateIM::BeginBorder(&SectionBrush);
		SlateIM::Padding(FMargin(4));
		SlateIM::BeginHorizontalStack();
		{
			// D-Pad
			SlateIM::BeginVerticalStack();
			SlateIM::Text(TEXT("D-Pad"), FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
			SlateIM::Spacer(FVector2D(0.f, 2.f));
			SlateIM::HAlign(HAlign_Center);
			DrawGamepadButton(EKeys::Gamepad_DPad_Up, TEXT("Up"));
			SlateIM::BeginHorizontalStack();
			DrawGamepadButton(EKeys::Gamepad_DPad_Left, TEXT("Left"));
			SlateIM::Spacer(FVector2D(8.f, 0.f));
			DrawGamepadButton(EKeys::Gamepad_DPad_Right, TEXT("Right"));
			SlateIM::EndHorizontalStack();
			SlateIM::HAlign(HAlign_Center);
			DrawGamepadButton(EKeys::Gamepad_DPad_Down, TEXT("Down"));
			SlateIM::EndVerticalStack();

			SlateIM::Spacer(FVector2D(20.f, 0.f));

			// Face Buttons
			SlateIM::BeginVerticalStack();
			SlateIM::Text(TEXT("Face Buttons"), FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
			SlateIM::Spacer(FVector2D(0.f, 2.f));
			SlateIM::HAlign(HAlign_Center);
			DrawGamepadButton(EKeys::Gamepad_FaceButton_Top, TEXT("Y"));
			SlateIM::BeginHorizontalStack();
			DrawGamepadButton(EKeys::Gamepad_FaceButton_Left, TEXT("X"));
			SlateIM::Spacer(FVector2D(8.f, 0.f));
			DrawGamepadButton(EKeys::Gamepad_FaceButton_Right, TEXT("B"));
			SlateIM::EndHorizontalStack();
			SlateIM::HAlign(HAlign_Center);
			DrawGamepadButton(EKeys::Gamepad_FaceButton_Bottom, TEXT("A"));
			SlateIM::EndVerticalStack();
		}
		SlateIM::EndHorizontalStack();
		SlateIM::EndBorder();
		SlateIM::Spacer(FVector2D(0.f, 4.f));

		// === Special Buttons ===
		SlateIM::BeginBorder(&SectionBrush);
		SlateIM::Padding(FMargin(4));
		SlateIM::Text(TEXT("Special"), FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
		SlateIM::BeginHorizontalStack();
		DrawGamepadButton(EKeys::Gamepad_Special_Left, TEXT("Select"));
		SlateIM::Spacer(FVector2D(10.f, 0.f));
		DrawGamepadButton(EKeys::Gamepad_Special_Right, TEXT("Start"));
		SlateIM::EndHorizontalStack();
		SlateIM::EndBorder();
		SlateIM::Spacer(FVector2D(0.f, 4.f));

		// === Analog Sticks ===
		SlateIM::BeginBorder(&SectionBrush);
		SlateIM::Padding(FMargin(4));
		SlateIM::BeginHorizontalStack();
		{
			DrawStickControl(TEXT("Left Stick"),
				EKeys::Gamepad_Left2D, EKeys::Gamepad_LeftThumbstick,
				Settings->bInvertLeftStickY, Settings->LeftStickSensitivity);

			SlateIM::Spacer(FVector2D(16.f, 0.f));

			DrawStickControl(TEXT("Right Stick"),
				EKeys::Gamepad_Right2D, EKeys::Gamepad_RightThumbstick,
				Settings->bInvertRightStickY, Settings->RightStickSensitivity);
		}
		SlateIM::EndHorizontalStack();
		SlateIM::EndBorder();

		// === Reset ===
		SlateIM::Spacer(FVector2D(0.f, 6.f));
		if (SlateIM::Button(TEXT("Reset All Injections")))
		{
			for (auto& Entry : Actions)
			{
				Entry.Value.Clear();
			}
		}

		SlateIM::EndScrollBox();
		SlateIM::EndBorder();
	}
	SlateIM::EndRoot();
}

#endif
