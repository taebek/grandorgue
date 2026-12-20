/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOGUIPanelNotebook.h"

#include "GOGUIPanelView.h"

GOGUIPanelNotebook::GOGUIPanelNotebook(wxWindow *parent)
  : wxAuiNotebook(
    parent,
    wxID_ANY,
    wxDefaultPosition,
    wxDefaultSize,
    wxAUI_NB_TOP | wxAUI_NB_TAB_MOVE | wxAUI_NB_SCROLL_BUTTONS
      | wxAUI_NB_CLOSE_ON_ALL_TABS | wxNO_BORDER) {
  Bind(wxEVT_AUINOTEBOOK_PAGE_CHANGED, &GOGUIPanelNotebook::OnPageChanged, this);
  UpdateTabBar();
}

void GOGUIPanelNotebook::UpdateTabBar() {
  const size_t pageCount = GetPageCount();

  // -1 means the default height
  SetTabCtrlHeight(pageCount > 1 || (pageCount == 1 && !GetView(0)) ? -1 : 0);
}

void GOGUIPanelNotebook::OnPageChanged(wxAuiNotebookEvent &event) {
  GOGUIPanelView *pView = GetSelectedView();

  if (pView)
    pView->FocusPanel();
  event.Skip();
}

void GOGUIPanelNotebook::AddView(
  GOGUIPanelView *pView, const wxString &title) {
  AddPage(pView, title, true);
  UpdateTabBar();
}

void GOGUIPanelNotebook::RemoveView(GOGUIPanelView *pView) {
  const int pageIndex = GetPageIndex(pView);

  if (pageIndex != wxNOT_FOUND) {
    RemovePage(pageIndex);
    UpdateTabBar();
  }
}

void GOGUIPanelNotebook::SelectView(GOGUIPanelView *pView) {
  const int pageIndex = GetPageIndex(pView);

  if (pageIndex != wxNOT_FOUND) {
    SetSelection(pageIndex);
    pView->FocusPanel();
  }
}

void GOGUIPanelNotebook::AddOtherPage(
  wxWindow *pWindow, const wxString &title, bool isToSelect) {
  AddPage(pWindow, title, isToSelect);
  UpdateTabBar();
}

void GOGUIPanelNotebook::RemoveOtherPage(wxWindow *pWindow) {
  const int pageIndex = GetPageIndex(pWindow);

  if (pageIndex != wxNOT_FOUND) {
    RemovePage(pageIndex);
    UpdateTabBar();
  }
}

GOGUIPanelView *GOGUIPanelNotebook::GetView(int pageIndex) const {
  return pageIndex >= 0 && pageIndex < (int)GetPageCount()
    ? dynamic_cast<GOGUIPanelView *>(GetPage(pageIndex))
    : nullptr;
}

bool GOGUIPanelNotebook::HasViews() const {
  for (int pageI = 0; pageI < (int)GetPageCount(); pageI++)
    if (GetView(pageI))
      return true;
  return false;
}

wxSize GOGUIPanelNotebook::GetNaturalSize() const {
  const GOGUIPanelView *pView = GetSelectedView();
  wxSize size(0, 0);

  if (pView)
    size = pView->GetNaturalSize();
  else {
    // not an organ panel in the front: the size of the largest organ panel,
    // but at least the best size of the front page
    const int selected = GetSelection();

    for (int pageI = 0; pageI < (int)GetPageCount(); pageI++) {
      const GOGUIPanelView *pPageView = GetView(pageI);

      if (pPageView)
        size.IncTo(pPageView->GetNaturalSize());
    }
    if (selected >= 0)
      size.IncTo(GetPage(selected)->GetBestSize());
  }
  if (GetTabCtrlHeight() > 0)
    size.IncBy(0, GetTabCtrlHeight());
  return size;
}
