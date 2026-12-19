/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOGUIPANELVIEW_H
#define GOGUIPANELVIEW_H

#include <wx/scrolwin.h>

#include "gui/document-base/GODocumentView.h"

class wxTopLevelWindow;

class GOGUIControl;
class GOGUIPanel;
class GOGUIPanelNotebook;
class GOGUIPanelWidget;

class GOGUIPanelView : public wxScrolledWindow, public GODocumentView {
private:
  GOGUIPanelWidget *m_panelwidget;
  GOGUIPanel *m_panel;
  wxTopLevelWindow *m_TopWindow;
  // the tabs of the main window containing the view, or nullptr if the view
  // has its own frame
  GOGUIPanelNotebook *p_notebook;
  // the panel size at 100% scaling
  wxSize m_NaturalSize;
  wxSize m_Scroll;

  /**
   * Initializes the members only. The public constructor and createEmbedded()
   * finish the initialization
   * @param pNotebook the tabs of the main window to place the view in, or
   *   nullptr if topWindow is the own frame of the view
   */
  GOGUIPanelView(
    GODocumentBase *doc,
    GOGUIPanel *panel,
    wxTopLevelWindow *topWindow,
    GOGUIPanelNotebook *pNotebook);
  /** Sets up a view placed inside the main window */
  void InitEmbedded();

  void OnSize(wxSizeEvent &event);
  void OnCharHook(wxKeyEvent &e);

public:
  GOGUIPanelView(
    GODocumentBase *doc, GOGUIPanel *panel, wxTopLevelWindow *parent);
  ~GOGUIPanelView();

  // creates a PanelView as a new tab of the main window (no own frame)
  static GOGUIPanelView *createEmbedded(
    GODocumentBase *doc,
    GOGUIPanel *panel,
    wxTopLevelWindow *mainWindow,
    GOGUIPanelNotebook *pNotebook);

  bool IsEmbedded() const { return p_notebook; }
  // the size of the panel at 100% scaling
  const wxSize &GetNaturalSize() const { return m_NaturalSize; }

  void AddEvent(GOGUIControl *control);

  // creates a PanelView and a wxFrame filled with this PanelView
  static GOGUIPanelView *createWithFrame(
    GODocumentBase *doc, GOGUIPanel *panel);
  void SyncState();

  // brings the own frame or the tab of the view to the front
  void ShowView() override;
  // lets the panel receive the computer keyboard events
  void FocusPanel();
  void Raise();
  bool Destroy();
  void RemoveView();

  DECLARE_EVENT_TABLE()
};

#endif
