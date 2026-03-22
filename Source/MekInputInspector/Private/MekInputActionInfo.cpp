#include "MekInputActionInfo.h"

#if WITH_MEK_INPUTINSPECTOR
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"

void FMekInputInjectionState::ApplyInjection(UEnhancedInputLocalPlayerSubsystem& Subsystem, bool bRepeatPulse)
{
	if (Action == nullptr || !HasPendingInjection())
		return;

	FInputActionValue Value;

	switch (Action->ValueType)
	{
	case EInputActionValueType::Boolean:
		Value = FInputActionValue(bRepeat ? bRepeatPulse : bPressed);
		break;

	case EInputActionValueType::Axis1D:
		Value = FInputActionValue(AxisValue);
		break;

	case EInputActionValueType::Axis2D:
		Value = FInputActionValue(FVector2D(AxisValue.X, AxisValue.Y));
		break;

	case EInputActionValueType::Axis3D:
		Value = FInputActionValue(AxisValue);
		break;
	}

	Subsystem.InjectInputForAction(Action, Value, {}, {});
}
#endif
