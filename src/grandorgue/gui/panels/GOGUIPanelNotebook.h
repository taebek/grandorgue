/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOGUIPANELNOTEBOOK_H
#define GOGUIPANELNOTEBOOK_H

#include <wx/aui/auibook.h>

class GOGUIPanelView;

/**
 * The tabs of the organ panels docked in the main window. There may be also
 * other tabs, not belonging to the organ (e.g. the MIDI playlist). The tab bar
 * is visible only if there are at least two tabs or the only tab is not an
 * organ panel
 */
class GOGUIPanelNotebook : public wxAuiNotebook {
private:
  /** Shows the tab bar only if there is something to choose from */
  void UpdateTabBar();

  void OnPageChanged(wxAuiNotebookEvent &event);

public:
  GOGUIPanelNotebook(wxWindow *parent);

  /** Adds a view, that is already a child of this notebook, as a new tab */
  void AddView(GOGUIPanelView *pView, const wxString &title);
  /** Removes the tab of the view. Does not destroy the view */
  void RemoveView(GOGUIPanelView *pView);
  /** Brings the tab of the view to the front */
  void SelectView(GOGUIPanelView *pView);

  /**
   * Adds a window, that is already a child of this notebook and is not an
   * organ panel, as a new tab
   */
  void AddOtherPage(wxWindow *pWindow, const wxString &title, bool isToSelect);
  /** Removes the tab of the window. Does not destroy the window */
  void RemoveOtherPage(wxWindow *pWindow);
  /** @return whether the window is a tab of this notebook */
  bool HasPage(wxWindow *pWindow) const {
    return GetPageIndex(pWindow) != wxNOT_FOUND;
  }

  /** @return the view of the tab, or nullptr if there is no such tab */
  GOGUIPanelView *GetView(int pageIndex) const;
  /** @return whether any of the tabs is an organ panel */
  bool HasViews() const;
  /** @return the view of the front tab, or nullptr if there are no tabs */
  GOGUIPanelView *GetSelectedView() const { return GetView(GetSelection()); }
  /** @return the size for showing the front panel at 100% scaling */
  wxSize GetNaturalSize() const;
};

#endif
