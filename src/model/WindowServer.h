/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */
#ifndef WINDOW_SERVER_H
#define WINDOW_SERVER_H


#include <Rect.h>

#include <vector>


class BBitmap;


// What newer versions of the window server (app_server) can do. Dock also
// runs on older ones, where these report that they aren't there.

static const uint32 kTransparentWindow = 0x80000000;
	// B_TRANSPARENT_WINDOW, which older headers don't have


// Whether windows can be see-through. Only changes with a restart.
bool		has_compositor();

// Has the window server keep the pictures of windows that get minimized from
// now on, for get_window_picture().
void		keep_window_pictures(bool keep);

// Scales the window's picture, with its tab, into the left top of a B_RGBA32
// bitmap; "used" is the part it takes up.
status_t	get_window_picture(int32 token, BBitmap* bitmap, BRect& used);

// The effect that windows minimize with, a setting of the whole system
bool		get_minimize_effect(bool& enabled);
	// returns false when the window server has none
void		set_minimize_effect(bool enabled);


// Whether windows can be moved and scaled while they open
bool		can_place_windows();

// Moves normal windows, also ones that are about to open, from where they are
// shown to the frames on the screen, scaled, until release_windows() puts them
// back where they really are. Only one application can do this at a time.
status_t	place_windows(const std::vector<int32>& tokens,
				const std::vector<BRect>& frames, uint8 alpha,
				uint32 milliseconds);
void		release_windows();


#endif	// WINDOW_SERVER_H
