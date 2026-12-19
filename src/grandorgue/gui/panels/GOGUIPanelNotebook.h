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
 * The tabs of the organ panels docked in the main window. The tab bar is
 * visible only if there are at least two panels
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

  /** @return the view of the tab, or nullptr if there is no such tab */
  GOGUIPanelView *GetView(int pageIndex) const;
  /** @return the view of the front tab, or nullptr if there are no tabs */
  GOGUIPanelView *GetSelectedView() const { return GetView(GetSelection()); }
  /** @return the size for showing the front panel at 100% scaling */
  wxSize GetNaturalSize() const;
};

#endif
