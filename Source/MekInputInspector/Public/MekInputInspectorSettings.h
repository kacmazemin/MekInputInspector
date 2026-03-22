#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MekInputInspectorSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Mek Input Inspector"))
class MEKINPUTINSPECTOR_API UMekInputInspectorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
	virtual FName GetSectionName() const override { return TEXT("Mek Input Inspector"); }

	// Actions Window Settings

	UPROPERTY(Config, EditAnywhere, Category = "Actions", meta = (ClampMin = "0.05", ClampMax = "10.0"))
	float RepeatPeriod = 0.5f;

	UPROPERTY(Config, EditAnywhere, Category = "Actions")
	bool bShowTableHeader = true;

	// Gamepad Widget Settings

	UPROPERTY(Config, EditAnywhere, Category = "Gamepad|Sticks")
	bool bInvertLeftStickY = false;

	UPROPERTY(Config, EditAnywhere, Category = "Gamepad|Sticks")
	bool bInvertRightStickY = false;

	UPROPERTY(Config, EditAnywhere, Category = "Gamepad|Sticks", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float LeftStickSensitivity = 5.0f;

	UPROPERTY(Config, EditAnywhere, Category = "Gamepad|Sticks", meta = (ClampMin = "0.1", ClampMax = "20.0"))
	float RightStickSensitivity = 1.0f;
};
