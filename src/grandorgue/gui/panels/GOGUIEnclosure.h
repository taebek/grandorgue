/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2025 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOGUIENCLOSURE_H
#define GOGUIENCLOSURE_H

#include <wx/colour.h>

#include <vector>

#include "primitives/GOBitmap.h"
#include "primitives/GOFont.h"

#include "GOGUIMidiControl.h"

class GOEnclosure;

class GOGUIEnclosure : public GOGUIMidiControl {
private:
  GOEnclosure *m_enclosure;
  unsigned m_FontSize;
  wxString m_FontName;
  GOFont m_Font;
  wxColor m_TextColor;
  wxString m_Text;
  wxRect m_TextRect;
  unsigned m_TextWidth;
  wxRect m_MouseRect;
  int m_MouseAxisStart;
  int m_MouseAxisEnd;
  unsigned m_TileOffsetX;
  unsigned m_TileOffsetY;
  std::vector<GOBitmap> m_Bitmaps;
  // true if the ODF uses a built-in enclosure style (no own bitmaps): it is
  // drawn as a flat level column with a percent display above it
  bool m_IsLevelColumn;

  // the heights of the parts of the level column control (not scaled)
  // the minimal height of the label
  int m_LabelHeight;
  int m_PercentHeight;
  // the label height at the last drawing: it is larger for a long label
  int m_ShownLabelHeight;

  wxRect GetLevelColumnRect() const;
  void DrawLevelColumn(GODC &dc);

public:
  GOGUIEnclosure(GOGUIPanel *panel, GOEnclosure *control);

  void Init(GOConfigReader &cfg, wxString group);
  void Load(GOConfigReader &cfg, wxString group);
  void Layout();

  void PrepareDraw(double scale, GOBitmap *background);
  void Draw(GODC &dc);
  bool HandleMousePress(int x, int y, bool right, GOGUIMouseState &state);
  bool HandleMouseScroll(int x, int y, int amount);
};

#endif
