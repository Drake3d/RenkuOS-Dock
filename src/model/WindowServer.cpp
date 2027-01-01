/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */


#include "WindowServer.h"

#include <dlfcn.h>

#include <Bitmap.h>

#include <AppServerLink.h>
#include <ServerProtocol.h>


// Looked up while running, as linking to them would keep Dock from starting
// on a RenkuOS that doesn't have them yet.
typedef bool (*is_composited_func)();
typedef status_t (*keep_previews_func)(bool keep);
typedef status_t (*get_preview_func)(int32 token, BBitmap* bitmap,
	uint32 flags, BRect* used);

static const char* kKeepPreviewsSymbol
	= "_ZN8BPrivate20keep_window_previewsEb";
static const char* kGetPreviewSymbol
	= "_ZN8BPrivate18get_window_previewEiP7BBitmapjP5BRect";

// BPrivate::window_transform_spec
struct window_placement {
	int32	token;
	BRect	frame;
	uint8	alpha;
	uint8	_reserved[3];
	int32	order;
};

typedef status_t (*set_transforms_func)(const window_placement* placements,
	int32 count, uint32 milliseconds);

static const char* kSetTransformsSymbol
	= "_ZN8BPrivate21set_window_transformsEPKNS_21window_transform_specEij";

static const size_t kMaxPlacements = 64;
	// kMaxWindowTransforms

static const uint32 kPreviewFit = 0x01;
static const uint32 kPreviewDecorator = 0x02;
	// WINDOW_PREVIEW_FIT and WINDOW_PREVIEW_DECORATOR


bool
has_compositor()
{
	static int32 sComposited = -1;
	if (sComposited < 0) {
		is_composited_func isComposited
			= (is_composited_func)dlsym(RTLD_DEFAULT, "is_composited_desktop");
		sComposited = isComposited != NULL && isComposited() ? 1 : 0;
	}
	return sComposited == 1;
}


void
keep_window_pictures(bool keep)
{
	keep_previews_func keepPreviews
		= (keep_previews_func)dlsym(RTLD_DEFAULT, kKeepPreviewsSymbol);
	if (keepPreviews != NULL && has_compositor())
		keepPreviews(keep);
}


status_t
get_window_picture(int32 token, BBitmap* bitmap, BRect& used)
{
	get_preview_func getPreview
		= (get_preview_func)dlsym(RTLD_DEFAULT, kGetPreviewSymbol);
	if (getPreview == NULL || !has_compositor())
		return B_NOT_SUPPORTED;
	return getPreview(token, bitmap, kPreviewFit | kPreviewDecorator, &used);
}


bool
get_minimize_effect(bool& enabled)
{
	// The codes of the protocol are only ever added to at the end, so an
	// older window server doesn't know this one and answers with an error.
	BPrivate::AppServerLink link;
	link.StartMessage(AS_GET_COMPOSITED_LAMP_EFFECT);

	int32 status;
	return link.FlushWithReply(status) == B_OK && status == B_OK
		&& link.Read<bool>(&enabled) == B_OK;
}


void
set_minimize_effect(bool enabled)
{
	bool current;
	if (!get_minimize_effect(current) || current == enabled)
		return;

	BPrivate::AppServerLink link;
	link.StartMessage(AS_SET_COMPOSITED_LAMP_EFFECT);
	link.Attach<bool>(enabled);
	link.Flush();
}


static set_transforms_func
set_transforms()
{
	return has_compositor()
		? (set_transforms_func)dlsym(RTLD_DEFAULT, kSetTransformsSymbol)
		: NULL;
}


bool
can_place_windows()
{
	return set_transforms() != NULL;
}


status_t
place_windows(const std::vector<int32>& tokens,
	const std::vector<BRect>& frames, uint8 alpha, uint32 milliseconds)
{
	set_transforms_func setTransforms = set_transforms();
	if (setTransforms == NULL)
		return B_NOT_SUPPORTED;
	if (tokens.empty() || tokens.size() != frames.size()
		|| tokens.size() > kMaxPlacements)
		return B_BAD_VALUE;

	std::vector<window_placement> placements(tokens.size());
	for (size_t i = 0; i < tokens.size(); i++) {
		placements[i].token = tokens[i];
		placements[i].frame = frames[i];
		placements[i].alpha = alpha;
		placements[i].order = (int32)(tokens.size() - i);
	}
	return setTransforms(&placements[0], (int32)placements.size(),
		milliseconds);
}


void
release_windows()
{
	set_transforms_func setTransforms = set_transforms();
	if (setTransforms != NULL)
		setTransforms(NULL, 0, 0);
			// Moving back in some time would overshoot: the window server
			// takes the window's shadow for a part of the window there.
}
