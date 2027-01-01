/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */
#ifndef SHRINKING_WINDOW_H
#define SHRINKING_WINDOW_H


#include <Messenger.h>
#include <Window.h>


class BBitmap;


// Stands in for a window that has just been minimized, as the window server
// takes that off the screen at once: it shows the window's last picture, in
// the same place, and can then be moved into the dock.
class ShrinkingWindow : public BWindow {
public:
	// Takes over the picture. Sends "ready" once it is on the screen.
								ShrinkingWindow(BRect frame, BBitmap* picture,
									const BMessenger& target, uint32 ready);

	// What the window server calls it, -1 if it isn't there
			int32				ServerToken() const;
};


#endif	// SHRINKING_WINDOW_H
