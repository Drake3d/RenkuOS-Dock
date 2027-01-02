/*
 * Copyright 2026, RenkuOS contributors.
 * SPDX-License-Identifier: MIT
 */
#ifndef DOCK_VIEW_H
#define DOCK_VIEW_H


#include <Invoker.h>
#include <Messenger.h>
#include <Node.h>
#include <View.h>

#include <vector>

#include "DockSettings.h"


class BBitmap;
class BMessageRunner;
class DockItem;
class ShrinkingWindow;
struct client_window_info;
struct app_info;


class DockView : public BView {
public:
								DockView();
	virtual						~DockView();

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseUp(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

			void				ScreenChanged();
			void				WorkspaceChanged();

private:
	// model
			void				_LoadPinnedItems();
			void				_AddRunningApps();
			void				_AddTeam(const app_info& info);
			DockItem*			_AddApp(const entry_ref& ref,
									const char* signature, bool pinned,
									int32 index = -1);
			void				_AppLaunched(BMessage* message);
			void				_AppQuit(BMessage* message);
			int32				_PinnedEnd() const;
			int32				_RunningEnd() const;
			int32				_RecentEnd() const;
			void				_UpdateRecents();
			void				_UpdateWindowPolling();
			void				_UpdateMinimizedWindows();
			void				_UpdateSeparators();
			void				_SavePinned();
			DockItem*			_ItemForId(int32 id) const;
			int32				_IndexOf(const DockItem* item) const;
			void				_MoveItem(DockItem* item, int32 index);
			void				_SetPinned(DockItem* item, bool pinned);

	// actions
			void				_ActivateItem(DockItem* item);
			void				_LaunchItem(DockItem* item,
									BMessage* refs = NULL);
			void				_OpenInTracker(const entry_ref& ref,
									const entry_ref* select = NULL);
			void				_QuitItem(DockItem* item);
			void				_HideItem(DockItem* item);
			void				_ShowContextMenu(DockItem* item,
									BPoint where);
			void				_MoveToTrash(BMessage* refs);
			void				_ConfirmEmptyTrash();
			void				_EmptyTrash();
			void				_HandleDrop(BMessage* message);

	// geometry: "along" runs the length of the dock, "depth" from the
	// screen edge it sits on towards the middle of the screen
			bool				_IsVertical() const;
			float				_Along(BPoint point) const;
			float				_Depth(BPoint point) const;
			BPoint				_MapPoint(float along, float depth) const;
			BRect				_MapRect(float along0, float along1,
									float depth0, float depth1) const;
			float				_DockCenter() const;
			BRect				_EdgeFrame(float along0, float along1,
									float gap, float extent) const;
			float				_IconFarDepth(const DockItem* item) const;
			float				_ShelfHeight() const;
			float				_Headroom() const;
			float				_SideRoom() const;
			float				_BaseWidth() const;
			BRect				_ShelfRect() const;
			BRect				_IconRect(const DockItem* item) const;
			float				_BounceOffset(const DockItem* item,
									bigtime_t now) const;
			void				_Layout();
			DockItem*			_ItemAt(BPoint where, bool iconOnly) const;
			int32				_InsertIndexFor(float x) const;
			BRect				_ScreenRectFor(const DockItem* item) const;

	// window frame and background
			bool				_IsSeeThrough() const;
			void				_UpdateSeeThrough();
			bool				_NeedsHeadroom() const;
			void				_UpdateFrame();
			bool				_ShiftPicture(BRect from, BRect to);
			void				_CaptureBackground(bool everything);
			void				_RefreshStrip();
			void				_FetchNeighborLine(
									std::vector<uint32>& line) const;
			void				_CheckDesktopPicture();
			void				_GrowWindows(const std::vector<int32>& tokens,
									BRect from);
			void				_WatchGrowingWindows();
			bool				_StartGrowRunner(bigtime_t interval);
			bool				_AnimatesWindows() const;
			void				_WatchWindows();
			void				_CheckWatchedWindows();
			DockItem*			_ItemForWindow(int32 token,
									team_id team) const;
			void				_ShrinkWindow(
									const client_window_info* info);
			void				_MoveShrinkingWindows();
			void				_EndShrinking();
			BRect				_RestingRect(const DockItem* item);
			void				_BlurBackground();
			void				_AllocateBuffers();
			bool				_FetchDeskbarFrame();
			bool				_UpdateDeskbarClearance();

	// animation
			void				_StartAnimation();
			void				_Animate();
			void				_SetHovering(bool hovering);
			void				_UpdateHover(BPoint where);
			void				_SyncHover();
			void				_ScheduleAutoHide();
			void				_Reveal();

	// settings
			void				_ApplySettings(const DockSettings& settings);
			void				_ShowSettings();

	// drawing
			void				_Redraw();
			void				_Render(BView* view);
			void				_ClearBuffer();
			void				_SetAlphaMode(BView* view) const;
			void				_DrawShelf(BView* view, BRect shelf);
			void				_DrawItem(BView* view, DockItem* item);
			void				_DrawLabel(BView* view, DockItem* item);

			DockSettings		fSettings;
			std::vector<DockItem*> fItems;
			DockItem*			fRunningSeparator;
			DockItem*			fRecentSeparator;
			DockItem*			fTrashSeparator;
				// before the minimized windows and the Trash
			DockItem*			fWindowSeparator;
				// between them
			DockItem*			fTrash;
			DockItem*			fPlaceholder;
			int32				fNextId;
			node_ref			fTrashNode;
			BMessenger			fTrashAlert;
			BInvoker			fTrashInvoker;
				// brings back the alert's answer; BAlert doesn't free it

			BBitmap*			fBackground;
			BBitmap*			fBlurred;
			BRect				fBackgroundFrame;
				// screen area that fBackground and fBlurred cover
			BBitmap*			fBuffer;
			BRect				fBufferFrame;
				// the window frame whose picture fBuffer has
			BView*				fBufferView;
			BRect				fScreenFrame;
			BRect				fDeskbarFrame;
				// invalid when Deskbar isn't running
			float				fSpanStart;
			float				fSpanEnd;
				// the stretch of the dock's edge that's clear of Deskbar
			float				fEdgeOffset;
				// how far Deskbar pushes the dock away from its edge

			BMessageRunner*		fAnimationRunner;
			BMessageRunner*		fAutoHideRunner;
			BMessageRunner*		fWindowRunner;
			BMessageRunner*		fDeskbarRunner;
			bigtime_t			fLastTick;

			BPoint				fMouse;
			bool				fHovering;
			float				fMagnify;
			int32				fLastMagnification;
				// restored when magnification is switched back on
			bool				fHidden;
			float				fHideProgress;
			bigtime_t			fSmoothUntil;
			BRect				fShelf;
			float				fShelfStart;
			float				fShelfEnd;
			float				fShelfNear;
			BMessenger			fSettingsWindow;
			DockItem*			fLabelItem;

			DockItem*			fPressedItem;
			BPoint				fPressPoint;
			bool				fDragging;
			bool				fDragRemoves;
			DockItem*			fDropTarget;
			bool				fMenuOpen;
			bool				fRedrawPending;

			std::vector<int32>	fGrowingWindows;
				// waiting in the dock until they are open
			BMessageRunner*		fGrowRunner;
			bigtime_t			fGrowStart;
			bigtime_t			fGrowShown;
				// when the first of them was open, or 0
			bool				fGrowing;

			struct shrinking_window {
				ShrinkingWindow*	window;
				BRect				frame;
				int32				minimized;
					// the token of the window it stands in for
				team_id				team;
				bigtime_t			until;
			};
			BView*				fClickWatcher;
			BMessageRunner*		fWatchRunner;
			bigtime_t			fWatchUntil;
			std::vector<int32>	fWatched;
				// open when the last click came
			std::vector<shrinking_window> fShrinking;
				// stand-ins for minimized ones, on their way into the dock

			node_ref			fDesktopNode;
			bigtime_t			fCheckPictureUntil;
			std::vector<uint32>	fCapturedLine;
				// the desktop beside the dock at the last full capture
			std::vector<uint32>	fLastLine;
				// and when it was last looked at
};


#endif	// DOCK_VIEW_H
