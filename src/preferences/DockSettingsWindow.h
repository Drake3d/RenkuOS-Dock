/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */
#ifndef DOCK_SETTINGS_WINDOW_H
#define DOCK_SETTINGS_WINDOW_H


#include <Messenger.h>
#include <Window.h>

#include "DockSettings.h"


class BButton;
class BCheckBox;
class BMenuField;
class BSlider;
class IconChoiceView;


enum {
	kMsgApplySettings	= 'dkSA',
		// to the dock: appearance fields as in DockSettings::Archive...()
	kMsgSettingsUpdated	= 'dkSU',
		// to the settings window: the dock's current appearance
	kMsgShowSettings	= 'dkSS',
		// open the settings window, or bring it to the front
	kMsgWatchSettings	= 'dkSW'
		// to the dock: "target" messenger gets kMsgSettingsUpdated
};


class DockSettingsWindow : public BWindow {
public:
								DockSettingsWindow(BMessenger dock,
									const DockSettings& settings);
									// inside the dock
								DockSettingsWindow();
									// the Dock preferences app: reads the
									// settings file and finds the dock by
									// its signature

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();
	virtual	void				WindowActivated(bool active);

private:
			void				_Init();
			BMenuField*			_FutureMenuField(const char* name,
									const char* first, const char* second,
									const char* third);
									// a disabled choice, for options that
									// aren't available yet
			void				_UpdateControls();
			void				_SendSettings();
			bool				_WatchDock();

			BMessenger			fDock;
			bool				fStandalone;
			team_id				fWatchedTeam;
				// the Dock that sends this window its changes
			DockSettings		fSettings;

			BMenuField*			fPositionField;
			BMenuField*			fAnimationField;
			BSlider*			fSizeSlider;
			BSlider*			fMagnifySlider;
			BSlider*			fTransparencySlider;
			BCheckBox*			fSeeThroughBox;
			BCheckBox*			fMinimizeIntoAppBox;
			BCheckBox*			fWindowPicturesBox;
			BCheckBox*			fAnimateWindowsBox;
			BCheckBox*			fStartAtLoginBox;
			BCheckBox*			fAutoHideBox;
			BCheckBox*			fAnimateLaunchBox;
			BCheckBox*			fShowIndicatorsBox;
			BCheckBox*			fShowRecentsBox;
			IconChoiceView*		fIconChoice;
			BButton*			fDefaultsButton;
};


#endif	// DOCK_SETTINGS_WINDOW_H
