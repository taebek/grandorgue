/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOGUICONTROL_H
#define GOGUICONTROL_H

#include <wx/gdicmn.h>
#include <wx/string.h>

#include "control/GOControlChangedHandler.h"

#include "GOGUIPanel.h"
#include "GOSaveableObject.h"

class GOGUIDisplayMetrics;
class GOGUILayoutEngine;
class GOGUIMouseState;
class GOGUIPanel;
class GOBitmap;
class GOConfigReader;
class GOControl;
class GODC;

class GOGUIControl : private GOSaveableObject,
                     protected GOControlChangedHandler {
protected:
  GOGUIPanel *p_panel;
  GOGUIDisplayMetrics *p_metrics;
  GOGUILayoutEngine *p_layout;
  GOControl *p_control;
  wxRect m_BoundingRect;
  bool m_DrawPending;

  void Init(GOConfigReader &cfg, wxString group);
  void Save(GOConfigWriter &cfg) override;

  /**
   * Sets the coordinates of m_BoundingRect that are not set yet (equal to
   * wxDefaultCoord) to x and y. The coordinates set explicitly (e.g. from the
   * ODF) are kept.
   * @param x the value for an unset X
   * @param y the value for an unset Y
   */
  void SetPositionIfUnset(int x, int y);

  void ControlChanged(GOControl *control) override;

public:
  GOGUIControl(GOGUIPanel *panel, GOControl *pControl);
  virtual ~GOGUIControl();

  GOControl *GetControl() const { return p_control; }

  GODocumentBase *GetDocument() const {
    return p_panel ? p_panel->GetDocument() : nullptr;
  }

  virtual void Load(GOConfigReader &cfg, wxString group);
  virtual void Layout();

  virtual void PrepareDraw(double scale, GOBitmap *background);
  virtual void Draw(GODC &dc);
  /**
   * Draws the things shown over the panel (e.g. the frame of a keyboard).
   * Contrary to Draw(), it draws directly to the screen on each repaint, so it
   * may draw outside of the bounding rectangle, and nothing has to be erased
   */
  virtual void DrawOverlay(GODC &dc) {}
  virtual const wxRect &GetBoundingRect();
  /**
   * Returns the rectangle to be repainted on the screen after Draw(). It is
   * larger than the bounding rectangle if the overlay has been changed since
   * the last call
   */
  virtual wxRect TakeRefreshRect() { return m_BoundingRect; }
  virtual bool HandleMousePress(
    int x, int y, bool right, GOGUIMouseState &state);
  virtual bool HandleMouseScroll(int x, int y, int amount);
};

#endif
