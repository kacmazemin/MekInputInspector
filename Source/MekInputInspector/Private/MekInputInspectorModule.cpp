#include "MekInputInspectorModule.h"

#if WITH_MEK_INPUTINSPECTOR
#include "MekInputWindow_Actions.h"
#include "MekInputWidget_Gamepad.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#endif

#if WITH_EDITOR
#include "Framework/Application/SlateApplication.h"
#include "Editor/EditorEngine.h"
#include "Editor/UnrealEdEngine.h"
#include "UnrealEdGlobals.h"
#include "Editor.h"
#include "ToolMenu.h"
#include "ToolMenuEntry.h"
#include "ToolMenuMisc.h"
#include "ToolMenuSection.h"
#include "ToolMenus.h"
#include "Styling/AppStyle.h"
#endif

#define LOCTEXT_NAMESPACE "FMekInputInspectorModule"

#if WITH_MEK_INPUTINSPECTOR

void FMekInputInspectorModule::ToggleGamepadWidget(UWorld* World)
{
	if (!World)
		return;

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
		return;

	ULocalPlayer* LocalPlayer = PC->GetLocalPlayer();
	if (!LocalPlayer)
		return;

	TWeakObjectPtr<ULocalPlayer> Key = LocalPlayer;
	TSharedPtr<FMekInputWidget_Gamepad>& Widget = GamepadWidgets.FindOrAdd(Key);

	if (Widget.IsValid() && Widget->IsWidgetEnabled())
	{
		Widget->Reset();
		Widget->DisableWidget();
		Widget.Reset();
		GamepadWidgets.Remove(Key);
	}
	else
	{
		Widget = MakeShared<FMekInputWidget_Gamepad>();
		Widget->SetLocalPlayer(LocalPlayer);
		Widget->EnableWidget();
	}
}

#if WITH_EDITOR
static bool HasPlayWorld()
{
	return GEditor && GEditor->PlayWorld != nullptr;
}

static bool HasPlayWorldAndRunning()
{
	return HasPlayWorld() && GUnrealEd && !GUnrealEd->PlayWorld->bDebugPauseExecution;
}

static void ShowActionsPressed(const FString)
{
	if (GUnrealEd && GUnrealEd->PlayWorld)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(GUnrealEd->PlayWorld, TEXT("MekInspector.ShowActions"));
	}
}

static void ShowGamepadPressed(const FString)
{
	if (GUnrealEd && GUnrealEd->PlayWorld)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(GUnrealEd->PlayWorld, TEXT("MekInspector.ShowGamepad"));
	}
}

static TSharedRef<SWidget> MekDebugButtons()
{
	FMenuBuilder MenuBuilder(true, nullptr);

	MenuBuilder.AddMenuEntry(
		FText::FromString(TEXT("Input Actions")),
		LOCTEXT("ActionsDesc", "Show Enhanced Input Actions debugger"),
		FSlateIcon(),
		FUIAction(
			FExecuteAction::CreateStatic(&ShowActionsPressed, FString()),
			FCanExecuteAction::CreateStatic(&HasPlayWorldAndRunning),
			FIsActionChecked(),
			FIsActionButtonVisible::CreateStatic(&HasPlayWorldAndRunning)
		)
	);

	MenuBuilder.AddMenuEntry(
		FText::FromString(TEXT("Gamepad Overlay")),
		LOCTEXT("GamepadDesc", "Toggle Gamepad overlay widget"),
		FSlateIcon(),
		FUIAction(
			FExecuteAction::CreateStatic(&ShowGamepadPressed, FString()),
			FCanExecuteAction::CreateStatic(&HasPlayWorldAndRunning),
			FIsActionChecked(),
			FIsActionButtonVisible::CreateStatic(&HasPlayWorldAndRunning)
		)
	);

	return MenuBuilder.MakeWidget();
}

static void RegisterEditorMenus()
{
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& Section = Menu->AddSection("MekInputInspector", TAttribute<FText>(), FToolMenuInsert("Play", EToolMenuInsertType::After));

	FToolMenuEntry Entry = FToolMenuEntry::InitComboButton(
		"MekInputMenu",
		FUIAction(
			FExecuteAction(),
			FCanExecuteAction::CreateStatic(&HasPlayWorld),
			FIsActionChecked(),
			FIsActionButtonVisible::CreateStatic(&HasPlayWorld)),
		FOnGetContent::CreateStatic(&MekDebugButtons),
		LOCTEXT("Mek_Label", "Input Debug"),
		LOCTEXT("Mek_Tooltip", "Mek Input Inspector tools"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "InputIcon")
	);
	Entry.StyleNameOverride = "CalloutToolbar";
	Section.AddEntry(Entry);
}
#endif // WITH_EDITOR

#endif // WITH_MEK_INPUTINSPECTOR

void FMekInputInspectorModule::StartupModule()
{
#if WITH_MEK_INPUTINSPECTOR

	// The Actions window is self-registering via FSlateIMWindowBase constructor
	// (it registers the console command MekInspector.ShowActions automatically)
	ActionsWindow = MakeShared<FMekInputWindow_Actions>();

	// Register as a module member so it is torn down in ShutdownModule()
	// before the console manager is destroyed (avoids static destruction crash).
	ShowGamepadCmd = MakeUnique<FAutoConsoleCommandWithWorld>(
		TEXT("MekInspector.ShowGamepad"),
		TEXT("Toggles the Mek Gamepad overlay widget"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (!World)
			{
				UE_LOG(LogTemp, Warning, TEXT("MekInspector.ShowGamepad: No world context."));
				return;
			}
			FMekInputInspectorModule& Mod = FMekInputInspectorModule::Get();
			Mod.ToggleGamepadWidget(World);
		})
	);

#if WITH_EDITOR
	if (FSlateApplication::IsInitialized())
	{
		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&RegisterEditorMenus));
	}
#endif

	// Clean up gamepad widgets when worlds are destroyed
	WorldCleanupHandle = FWorldDelegates::OnWorldCleanup.AddLambda([this](UWorld* World, bool, bool)
	{
		TArray<TWeakObjectPtr<ULocalPlayer>> ToRemove;
		for (auto& [Player, Widget] : GamepadWidgets)
		{
			if (Player.IsValid())
			{
				if (Player->GetWorld() == World && Widget.IsValid())
				{
					Widget->Reset();
					Widget->DisableWidget();
					Widget.Reset();
				}
				ToRemove.Add(Player);
			}
			else
			{
				if (Widget.IsValid())
				{
					Widget->Reset();
					Widget->DisableWidget();
					Widget.Reset();
				}
			}
		}

		for (auto& Player : ToRemove)
		{
			GamepadWidgets.Remove(Player);
		}
		GamepadWidgets.Remove(nullptr);
	});

#endif
}

void FMekInputInspectorModule::ShutdownModule()
{
#if WITH_MEK_INPUTINSPECTOR
	ShowGamepadCmd.Reset();

	FWorldDelegates::OnWorldCleanup.Remove(WorldCleanupHandle);

	for (auto& [Player, Widget] : GamepadWidgets)
	{
		if (Widget.IsValid())
		{
			Widget->Reset();
			Widget->DisableWidget();
		}
	}
	GamepadWidgets.Empty();
	ActionsWindow.Reset();
#endif
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMekInputInspectorModule, MekInputInspector)
