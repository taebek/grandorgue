/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOGUIMANUAL_H
#define GOGUIMANUAL_H

#include <vector>

#include "primitives/GOBitmap.h"

#include "GOGUIMidiControl.h"
#include "GOTimerCallback.h"

class GOManual;

class GOGUIManual : public GOGUIMidiControl, private GOTimerCallback {
private:
  typedef struct {
    unsigned MidiNumber;
    bool IsSharp;
    wxRect Rect;
    wxRect MouseRect;
    GOBitmap OnBitmap;
    GOBitmap OffBitmap;
  } KeyInfo;

  GOManual *m_manual;
  unsigned m_ManualNumber;
  std::vector<KeyInfo> m_Keys;
  wxPoint m_LeftTop;

  // Whether a key is pressed now or it was a moment ago
  bool m_IsInUse;
  // Whether m_IsInUse has been changed since the last TakeRefreshRect() call
  bool m_IsFrameChanged;

  bool IsAnyKeyDown() const;
  void SetInUse(bool isInUse);
  /** Updates m_IsInUse according to the keys being pressed */
  void UpdateInUse();
  /** Called when no key has been pressed for a while: hides the frame */
  void HandleTimer() override;
  /** Returns the outer bounds of the frame around the keyboard */
  wxRect GetFrameRect() const;

public:
  GOGUIManual(GOGUIPanel *panel, GOManual *manual, unsigned manual_number);
  ~GOGUIManual();

  bool IsSharp(unsigned key);
  unsigned GetKeyCount();

  void Init(GOConfigReader &cfg, wxString group);
  void Load(GOConfigReader &cfg, wxString group);
  void Layout();

  void PrepareDraw(double scale, GOBitmap *background);
  void Draw(GODC &dc);
  void DrawOverlay(GODC &dc) override;
  wxRect TakeRefreshRect() override;
  bool HandleMousePress(int x, int y, bool right, GOGUIMouseState &state);
};

#endif
