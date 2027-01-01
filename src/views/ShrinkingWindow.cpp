/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */


#include "ShrinkingWindow.h"

#include <stdlib.h>
#include <string.h>

#include <Application.h>
#include <Bitmap.h>
#include <String.h>
#include <View.h>

#include <WindowInfo.h>

#include "WindowServer.h"


class PictureView : public BView {
public:
	PictureView(BRect frame, BBitmap* picture, const BMessenger& target,
		uint32 ready)
		:
		BView(frame, "picture", B_FOLLOW_NONE, B_WILL_DRAW),
		fPicture(picture),
		fTarget(target),
		fReady(ready)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~PictureView()
	{
		delete fPicture;
	}

	virtual void Draw(BRect updateRect)
	{
		// with its own alpha, such as beside the tab
		SetDrawingMode(B_OP_COPY);
		DrawBitmap(fPicture, B_ORIGIN);
		Sync();
		if (fReady != 0) {
			BMessage message(fReady);
			fTarget.SendMessage(&message, (BHandler*)NULL, 0);
			fReady = 0;
		}
	}

private:
	BBitmap*	fPicture;
	BMessenger	fTarget;
	uint32		fReady;
};


ShrinkingWindow::ShrinkingWindow(BRect frame, BBitmap* picture,
	const BMessenger& target, uint32 ready)
	:
	BWindow(frame, "", B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_MOVABLE | B_NOT_RESIZABLE | B_NOT_ZOOMABLE
			| B_NOT_MINIMIZABLE | B_NOT_CLOSABLE | B_AVOID_FOCUS
			| B_NO_WORKSPACE_ACTIVATION | kTransparentWindow)
{
	// A name to find it by
	BString name("Dock window ");
	name << Thread() << " " << (int64)(addr_t)this;
	SetTitle(name.String());
	AddChild(new PictureView(Bounds(), picture, target, ready));
}


int32
ShrinkingWindow::ServerToken() const
{
	int32 found = -1;
	int32 count = 0;
	int32* tokens = get_token_list(be_app->Team(), &count);
	for (int32 i = 0; tokens != NULL && i < count && found < 0; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info != NULL && strcmp(info->name, Title()) == 0)
			found = info->server_token;
		free(info);
	}
	free(tokens);
	return found;
}
