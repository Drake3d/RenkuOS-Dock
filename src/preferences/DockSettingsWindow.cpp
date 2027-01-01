/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */


#include "DockSettingsWindow.h"

#include <math.h>

#include <algorithm>

#include <Application.h>
#include <Box.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SeparatorView.h>
#include <Slider.h>
#include <StringView.h>

#include "DockIcons.h"
#include "IconChoiceView.h"
#include "WindowServer.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "DockSettingsWindow"


enum {
	kMsgPosition		= 'dsPo',
	kMsgSize			= 'dsSz',
	kMsgMagnification	= 'dsMg',
	kMsgAutoHide		= 'dsAh',
	kMsgMinimizeIntoApp	= 'dsMi',
	kMsgAnimateLaunch	= 'dsAl',
	kMsgShowIndicators	= 'dsSi',
	kMsgShowRecents		= 'dsSr',
	kMsgAppIcon			= 'dsIc',
	kMsgStartAtLogin	= 'dsLg',
	kMsgSeeThrough		= 'dsSt',
	kMsgTransparency	= 'dsTr',
	kMsgWindowPictures	= 'dsWp',
	kMsgAnimation		= 'dsAn',
	kMsgAnimateWindows	= 'dsAw',
	kMsgDefaults		= 'dsDf'
};


static const uint32 kWindowFlags = B_NOT_RESIZABLE | B_NOT_ZOOMABLE
	| B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE;


DockSettingsWindow::DockSettingsWindow(BMessenger dock,
	const DockSettings& settings)
	:
	BWindow(BRect(0, 0, 360, 240), B_TRANSLATE("Dock settings"),
		B_TITLED_WINDOW, kWindowFlags),
	fDock(dock),
	fStandalone(false),
	fWatchedTeam(-1),
	fSettings(settings)
{
	_Init();
}


DockSettingsWindow::DockSettingsWindow()
	:
	BWindow(BRect(0, 0, 360, 240), B_TRANSLATE_SYSTEM_NAME("Dock"),
		B_TITLED_WINDOW, kWindowFlags),
	fStandalone(true),
	fWatchedTeam(-1)
{
	fSettings.Load();
	_Init();
	_WatchDock();
}


bool
DockSettingsWindow::QuitRequested()
{
	if (fStandalone)
		be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
DockSettingsWindow::WindowActivated(bool active)
{
	// The minimize effect can also be changed in Appearance, and Dock may
	// have been restarted.
	if (active) {
		_WatchDock();
		_UpdateControls();
	}
	BWindow::WindowActivated(active);
}


void
DockSettingsWindow::_Init()
{
	BPopUpMenu* positionMenu = new BPopUpMenu("position");
	struct { const char* label; int32 position; } kPositions[] = {
		{ B_TRANSLATE("Bottom"), DOCK_POSITION_BOTTOM },
		{ B_TRANSLATE("Left"), DOCK_POSITION_LEFT },
		{ B_TRANSLATE("Right"), DOCK_POSITION_RIGHT },
		{ B_TRANSLATE("Top"), DOCK_POSITION_TOP }
	};
	for (size_t i = 0; i < sizeof(kPositions) / sizeof(kPositions[0]); i++) {
		BMessage* message = new BMessage(kMsgPosition);
		message->AddInt32("position", kPositions[i].position);
		positionMenu->AddItem(new BMenuItem(kPositions[i].label, message));
	}
	fPositionField = new BMenuField("position", NULL, positionMenu);

	fSizeSlider = new BSlider("size", B_TRANSLATE("Size"),
		new BMessage(kMsgSize), DockSettings::kMinIconSize,
		DockSettings::kMaxIconSize, B_HORIZONTAL);
	fSizeSlider->SetLimitLabels(B_TRANSLATE("Small"), B_TRANSLATE("Large"));
	fSizeSlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fSizeSlider->SetHashMarkCount(5);

	fMagnifySlider = new BSlider("magnification",
		B_TRANSLATE("Magnification"), new BMessage(kMsgMagnification), 0,
		DockSettings::kMaxMagnification, B_HORIZONTAL);
	fMagnifySlider->SetLimitLabels(B_TRANSLATE("Off"), B_TRANSLATE("Large"));
	fMagnifySlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fMagnifySlider->SetHashMarkCount(5);
	fMagnifySlider->SetKeyIncrementValue(5);

	fSeeThroughBox = new BCheckBox("see through",
		B_TRANSLATE("See-through Dock"), new BMessage(kMsgSeeThrough));
	fTransparencySlider = new BSlider("transparency",
		B_TRANSLATE("Transparency"), new BMessage(kMsgTransparency), 0,
		DockSettings::kMaxTransparency, B_HORIZONTAL);
	fTransparencySlider->SetLimitLabels(B_TRANSLATE("Solid"),
		B_TRANSLATE("Clear"));
	fTransparencySlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fTransparencySlider->SetHashMarkCount(5);
	fTransparencySlider->SetKeyIncrementValue(5);

	fWindowPicturesBox = new BCheckBox("window pictures",
		B_TRANSLATE("Show pictures of minimized windows"),
		new BMessage(kMsgWindowPictures));
	fAnimateWindowsBox = new BCheckBox("animate windows",
		B_TRANSLATE("Animate windows to and from the Dock"),
		new BMessage(kMsgAnimateWindows));

	fMinimizeIntoAppBox = new BCheckBox("minimize into app",
		B_TRANSLATE("Minimize windows into application icon"),
		new BMessage(kMsgMinimizeIntoApp));

	fStartAtLoginBox = new BCheckBox("start at login",
		B_TRANSLATE("Start Dock at login"), new BMessage(kMsgStartAtLogin));

	fAutoHideBox = new BCheckBox("auto hide",
		B_TRANSLATE("Automatically hide and show the Dock"),
		new BMessage(kMsgAutoHide));
	fAnimateLaunchBox = new BCheckBox("animate launch",
		B_TRANSLATE("Animate opening applications"),
		new BMessage(kMsgAnimateLaunch));
	fShowIndicatorsBox = new BCheckBox("show indicators",
		B_TRANSLATE("Show indicators for open applications"),
		new BMessage(kMsgShowIndicators));
	fShowRecentsBox = new BCheckBox("show recents",
		B_TRANSLATE("Show recent applications in Dock"),
		new BMessage(kMsgShowRecents));

	fIconChoice = new IconChoiceView("app icon", new BMessage(kMsgAppIcon));
	for (int32 i = 0; i < DOCK_ICON_COUNT; i++) {
		const void* data = NULL;
		size_t size = 0;
		dock_icon_data(i, &data, &size);
		fIconChoice->AddChoice(dock_icon_name(i), data, size);
	}

	fDefaultsButton = new BButton("defaults", B_TRANSLATE("Defaults"),
		new BMessage(kMsgDefaults));

	// Grouped like the Dock panel in macOS: the sizes, where the Dock is and
	// how windows minimize, and how it behaves. In two columns, to fit on
	// small screens.
	fSizeSlider->SetExplicitMinSize(BSize(be_plain_font->Size() * 14,
		B_SIZE_UNSET));
	fMagnifySlider->SetExplicitMinSize(BSize(be_plain_font->Size() * 14,
		B_SIZE_UNSET));

	BBox* sizeBox = new BBox("sizes");
	sizeBox->AddChild(BLayoutBuilder::Group<>(B_HORIZONTAL,
			B_USE_BIG_SPACING)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.Add(fSizeSlider)
		.Add(fMagnifySlider)
		.View());

	// The window server's own effect, for the whole system
	BPopUpMenu* animationMenu = new BPopUpMenu("minimize animation");
	for (int32 i = 0; i < 2; i++) {
		BMessage* message = new BMessage(kMsgAnimation);
		message->AddBool("enabled", i == 1);
		animationMenu->AddItem(new BMenuItem(i == 0 ? B_TRANSLATE("None")
			: B_TRANSLATE("Lava lamp"), message));
	}
	fAnimationField = new BMenuField("minimize animation", NULL,
		animationMenu);

	// A future enhancement, shown but not yet available: on RenkuOS it's up
	// to the window server, which always minimizes on a title bar
	// double-click.
	BMenuField* doubleClickField = _FutureMenuField("double-click action",
		B_TRANSLATE("Minimize"), B_TRANSLATE("Zoom"),
		B_TRANSLATE("Do nothing"));
	BStringView* doubleClickLabel = new BStringView("double-click label",
		B_TRANSLATE("Window title bar double-click action"));
	doubleClickLabel->SetHighUIColor(B_PANEL_TEXT_COLOR,
		B_DISABLED_MARK_TINT);
	doubleClickLabel->SetToolTip(B_TRANSLATE("Coming in a future version: "
		"this needs support in the window server."));

	BBox* lookBox = new BBox("look");
	BGroupView* lookGroup = new BGroupView(B_VERTICAL);
	BLayoutBuilder::Group<>(lookGroup)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.AddGroup(B_HORIZONTAL, B_USE_BIG_SPACING)
			.Add(fSeeThroughBox)
			.Add(fTransparencySlider)
		.End();
	lookBox->AddChild(lookGroup);
	if (!has_compositor()) {
		BStringView* note = new BStringView("compositor note",
			B_TRANSLATE("Live transparency, window pictures and window "
				"animations need\nthe compositor: turn it on in Appearance, "
				"then restart."));
		BFont font(be_plain_font);
		font.SetSize(ceilf(font.Size() * 0.9f));
		note->SetFont(&font);
		lookGroup->AddChild(note);
	}

	BBox* placeBox = new BBox("placement");
	placeBox->AddChild(BLayoutBuilder::Group<>(B_VERTICAL)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(new BStringView("position label",
				B_TRANSLATE("Dock position on screen")))
			.AddGlue()
			.Add(fPositionField)
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL)
			.Add(new BStringView("animation label",
				B_TRANSLATE("Minimized window animation")))
			.AddGlue()
			.Add(fAnimationField)
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL)
			.Add(doubleClickLabel)
			.AddGlue()
			.Add(doubleClickField)
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fMinimizeIntoAppBox)
		.Add(fWindowPicturesBox)
		.Add(fAnimateWindowsBox)
		.View());

	BBox* behaviorBox = new BBox("behavior");
	behaviorBox->AddChild(BLayoutBuilder::Group<>(B_VERTICAL)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.Add(fStartAtLoginBox)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fAutoHideBox)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fAnimateLaunchBox)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fShowIndicatorsBox)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fShowRecentsBox)
		.View());

	BBox* iconBox = new BBox("icon");
	iconBox->AddChild(BLayoutBuilder::Group<>(B_HORIZONTAL)
		.SetInsets(B_USE_DEFAULT_SPACING)
		.AddGroup(B_VERTICAL)
			.Add(new BStringView("icon label", B_TRANSLATE("Dock icon")))
			.AddGlue()
		.End()
		.AddGlue()
		.Add(fIconChoice)
		.View());

	BLayoutBuilder::Group<>(this, B_VERTICAL)
		.SetInsets(B_USE_WINDOW_SPACING)
		.AddGroup(B_HORIZONTAL)
			.AddGroup(B_VERTICAL)
				.Add(sizeBox)
				.Add(lookBox)
				.Add(placeBox)
				.AddGlue()
			.End()
			.AddGroup(B_VERTICAL)
				.Add(behaviorBox)
				.Add(iconBox)
				.AddGlue()
			.End()
		.End()
		.AddGroup(B_HORIZONTAL)
			.Add(fDefaultsButton)
			.AddGlue()
		.End();

	_UpdateControls();
	CenterOnScreen();
}


void
DockSettingsWindow::MessageReceived(BMessage* message)
{
	// Before a change is made on top of them, make sure the settings are
	// the running Dock's.
	bool reloaded = _WatchDock();

	switch (message->what) {
		case kMsgPosition:
			fSettings.position = message->GetInt32("position",
				DOCK_POSITION_BOTTOM);
			_SendSettings();
			break;

		case kMsgSize:
			fSettings.iconSize = fSizeSlider->Value();
			_SendSettings();
			break;

		case kMsgMagnification:
			fSettings.magnification = fMagnifySlider->Value();
			_SendSettings();
			break;

		case kMsgAutoHide:
			fSettings.autoHide = fAutoHideBox->Value() == B_CONTROL_ON;
			_SendSettings();
			break;

		case kMsgMinimizeIntoApp:
			fSettings.minimizeIntoApp
				= fMinimizeIntoAppBox->Value() == B_CONTROL_ON;
			_UpdateControls();
			_SendSettings();
			break;

		case kMsgSeeThrough:
			fSettings.seeThrough = fSeeThroughBox->Value() == B_CONTROL_ON;
			_UpdateControls();
			_SendSettings();
			break;

		case kMsgTransparency:
			fSettings.transparency = fTransparencySlider->Value();
			_SendSettings();
			break;

		case kMsgWindowPictures:
			fSettings.windowPictures
				= fWindowPicturesBox->Value() == B_CONTROL_ON;
			// Only windows with a tile of their own have a picture.
			if (fSettings.windowPictures)
				fSettings.minimizeIntoApp = false;
			_UpdateControls();
			_SendSettings();
			break;

		case kMsgAnimation:
			// Like the start at login, not one of the dock's settings
			set_minimize_effect(message->GetBool("enabled", false));
			_UpdateControls();
			break;

		case kMsgAnimateWindows:
			fSettings.animateWindows
				= fAnimateWindowsBox->Value() == B_CONTROL_ON;
			_SendSettings();
			break;

		case kMsgAnimateLaunch:
			fSettings.animateLaunch
				= fAnimateLaunchBox->Value() == B_CONTROL_ON;
			_SendSettings();
			break;

		case kMsgShowIndicators:
			fSettings.showIndicators
				= fShowIndicatorsBox->Value() == B_CONTROL_ON;
			_SendSettings();
			break;

		case kMsgShowRecents:
			fSettings.showRecents = fShowRecentsBox->Value() == B_CONTROL_ON;
			_SendSettings();
			break;

		case kMsgStartAtLogin:
			// Not one of the dock's settings: it's applied right here, so
			// it works whether or not Dock is running.
			DockSettings::SetStartsAtLogin(
				fStartAtLoginBox->Value() == B_CONTROL_ON);
			fStartAtLoginBox->SetValue(DockSettings::StartsAtLogin()
				? B_CONTROL_ON : B_CONTROL_OFF);
			break;

		case kMsgAppIcon:
			fSettings.appIcon = fIconChoice->Value();
			apply_dock_icon(fSettings.appIcon);
			_SendSettings();
			break;

		case kMsgDefaults:
		{
			int32 icon = fSettings.appIcon;
			fSettings.SetAppearanceDefaults();
			if (fSettings.appIcon != icon)
				apply_dock_icon(fSettings.appIcon);
			DockSettings::SetStartsAtLogin(true);
			_UpdateControls();
			_SendSettings();
			break;
		}

		case kMsgSettingsUpdated:
			// The dock changed something itself, from its menu.
			fSettings.UnarchiveAppearance(*message);
			_UpdateControls();
			break;

		case kMsgShowSettings:
			Activate();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}

	if (reloaded)
		_UpdateControls();
}


void
DockSettingsWindow::_UpdateControls()
{
	BMenu* menu = fPositionField->Menu();
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		if (item->Message()->GetInt32("position", -1) == fSettings.position)
			item->SetMarked(true);
	}

	fSizeSlider->SetValue(fSettings.iconSize);
	fMagnifySlider->SetValue(fSettings.magnification);
	fSeeThroughBox->SetValue(
		fSettings.seeThrough ? B_CONTROL_ON : B_CONTROL_OFF);
	fTransparencySlider->SetValue(fSettings.transparency);
	fTransparencySlider->SetEnabled(fSettings.seeThrough);
	fWindowPicturesBox->SetValue(
		fSettings.windowPictures && !fSettings.minimizeIntoApp
			? B_CONTROL_ON : B_CONTROL_OFF);
	fWindowPicturesBox->SetEnabled(has_compositor());

	bool effect = false;
	fAnimationField->SetEnabled(get_minimize_effect(effect));
	fAnimationField->Menu()->ItemAt(effect ? 1 : 0)->SetMarked(true);
	fAnimateWindowsBox->SetValue(
		fSettings.animateWindows ? B_CONTROL_ON : B_CONTROL_OFF);
	fAnimateWindowsBox->SetEnabled(can_place_windows() && !effect);
		// the lava lamp pours them out of the Deskbar
	fAutoHideBox->SetValue(fSettings.autoHide ? B_CONTROL_ON : B_CONTROL_OFF);
	fMinimizeIntoAppBox->SetValue(
		fSettings.minimizeIntoApp ? B_CONTROL_ON : B_CONTROL_OFF);
	fAnimateLaunchBox->SetValue(
		fSettings.animateLaunch ? B_CONTROL_ON : B_CONTROL_OFF);
	fShowIndicatorsBox->SetValue(
		fSettings.showIndicators ? B_CONTROL_ON : B_CONTROL_OFF);
	fIconChoice->SetValue(fSettings.appIcon);
	fStartAtLoginBox->SetValue(
		DockSettings::StartsAtLogin() ? B_CONTROL_ON : B_CONTROL_OFF);
	fShowRecentsBox->SetValue(
		fSettings.showRecents ? B_CONTROL_ON : B_CONTROL_OFF);
}


bool
DockSettingsWindow::_WatchDock()
{
	// Hear about changes made from the dock's own menu. A Dock started since
	// this window opened doesn't know about it, and may have other settings
	// by now: they're in the file, which it saves on every change.
	BMessenger dock(kDockSignature);
	if (!fStandalone || !dock.IsValid() || dock.Team() == fWatchedTeam)
		return false;

	BMessage watch(kMsgWatchSettings);
	watch.AddMessenger("target", BMessenger(this));
	if (dock.SendMessage(&watch) != B_OK)
		return false;
	fWatchedTeam = dock.Team();
	fSettings.Load();
	return true;
}


void
DockSettingsWindow::_SendSettings()
{
	BMessage message(kMsgApplySettings);
	fSettings.ArchiveAppearance(message);

	BMessenger dock = fDock;
	if (fStandalone)
		dock = BMessenger(kDockSignature);
	if (dock.SendMessage(&message) == B_OK)
		return;

	// The dock isn't running: it picks this up from the file when it starts.
	DockSettings settings;
	settings.Load();
	settings.UnarchiveAppearance(message);
	settings.Save();
}


BMenuField*
DockSettingsWindow::_FutureMenuField(const char* name, const char* first,
	const char* second, const char* third)
{
	BPopUpMenu* menu = new BPopUpMenu(name);
	menu->AddItem(new BMenuItem(first, NULL));
	menu->AddItem(new BMenuItem(second, NULL));
	if (third != NULL)
		menu->AddItem(new BMenuItem(third, NULL));
	menu->ItemAt(0)->SetMarked(true);

	BMenuField* field = new BMenuField(name, NULL, menu);
	field->SetEnabled(false);
	field->SetToolTip(B_TRANSLATE("Coming in a future version: this needs "
		"support in the window server."));
	return field;
}
