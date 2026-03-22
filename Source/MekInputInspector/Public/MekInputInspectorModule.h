#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_MEK_INPUTINSPECTOR
#include "SlateIM.h"
#include "SlateIMWidgetBase.h"
#endif

class MEKINPUTINSPECTOR_API FMekInputInspectorModule : public IModuleInterface
{
public:
	static FMekInputInspectorModule& Get()
	{
		static FMekInputInspectorModule& Singleton = FModuleManager::LoadModuleChecked<FMekInputInspectorModule>("MekInputInspector");
		return Singleton;
	}

	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

#if WITH_MEK_INPUTINSPECTOR
	void ToggleGamepadWidget(UWorld* World);

private:
	TSharedPtr<class FMekInputWindow_Actions> ActionsWindow;
	TMap<TWeakObjectPtr<class ULocalPlayer>, TSharedPtr<class FMekInputWidget_Gamepad>> GamepadWidgets;
	FDelegateHandle WorldCleanupHandle;

	TUniquePtr<FAutoConsoleCommandWithWorld> ShowGamepadCmd;
#endif
};
