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
  // -1 means the default height
  SetTabCtrlHeight(GetPageCount() > 1 ? -1 : 0);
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

GOGUIPanelView *GOGUIPanelNotebook::GetView(int pageIndex) const {
  return pageIndex >= 0 && pageIndex < (int)GetPageCount()
    ? dynamic_cast<GOGUIPanelView *>(GetPage(pageIndex))
    : nullptr;
}

wxSize GOGUIPanelNotebook::GetNaturalSize() const {
  const GOGUIPanelView *pView = GetSelectedView();
  wxSize size = pView ? pView->GetNaturalSize() : wxSize(0, 0);

  if (GetPageCount() > 1)
    size.IncBy(0, GetTabCtrlHeight());
  return size;
}
