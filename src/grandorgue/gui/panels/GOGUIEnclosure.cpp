/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOGUIEnclosure.h"

#include <algorithm>

#include <wx/intl.h>

#include "config/GOConfigReader.h"
#include "gui/wxcontrols/go_gui_utils.h"
#include "model/GOEnclosure.h"
#include "primitives/GODC.h"

#include "GOGUIDisplayMetrics.h"
#include "GOGUILayoutEngine.h"
#include "GOGUIMouseState.h"
#include "GOGUIPanel.h"

GOGUIEnclosure::GOGUIEnclosure(GOGUIPanel *panel, GOEnclosure *control)
  : GOGUIMidiControl(panel, control, control),
    m_enclosure(control),
    m_FontSize(0),
    m_FontName(),
    m_TextColor(0, 0, 0),
    m_Text(),
    m_TextWidth(0),
    m_MouseAxisStart(0),
    m_MouseAxisEnd(0),
    m_TileOffsetX(0),
    m_TileOffsetY(0),
    m_Bitmaps(0),
    m_IsLevelColumn(false),
    m_LabelHeight(0),
    m_PercentHeight(0),
    m_ShownLabelHeight(0) {
  p_layout->RegisterEnclosure(this);
}

void GOGUIEnclosure::Init(GOConfigReader &cfg, wxString group) {
  GOGUIControl::Init(cfg, group);

  unsigned bitmap_count = 16;

  for (unsigned i = 1; i <= bitmap_count; i++) {
    wxString bitmap = wxString::Format(
      wxT(GOBitmapPrefix "enclosure%c%02d"), wxT('B'), i - 1);

    m_Bitmaps.emplace_back();
    m_Bitmaps.back().SetSourceImage(p_panel->LoadImage(bitmap, wxEmptyString));
  }

  for (unsigned i = 1; i < m_Bitmaps.size(); i++)
    if (
      m_Bitmaps[0].GetSourceWidth() != m_Bitmaps[i].GetSourceWidth()
      || m_Bitmaps[0].GetSourceHeight() != m_Bitmaps[i].GetSourceHeight())
      throw wxString::Format(
        _("bitmap size does not match for '%s'"), group.c_str());

  int x, y, w, h;

  x = -1;
  y = -1;
  // fill the cell of the enclosure grid except the gaps between the cells
  w = std::max(
    (int)m_Bitmaps[0].GetSourceWidth(),
    (int)p_metrics->GetEnclosureWidth() - 6);
  h = std::max(
    (int)m_Bitmaps[0].GetSourceHeight(),
    (int)p_metrics->GetEnclosureHeight() - 2);
  m_BoundingRect = wxRect(x, y, w, h);

  m_TileOffsetX = 0;
  m_TileOffsetY = 0;

  m_TextColor = wxColour(0xFF, 0xFF, 0xFF);
  m_FontSize = 7;
  m_FontName = wxT("");
  m_Text = m_enclosure->GetName();

  x = 0;
  y = 0;
  w = m_BoundingRect.GetWidth() - x;
  h = m_BoundingRect.GetHeight() - y;
  m_TextRect = wxRect(x, y, w, h);
  m_TextWidth = m_TextRect.GetWidth();

  x = 0;
  y = 13;
  w = m_BoundingRect.GetWidth() - x;
  h = m_BoundingRect.GetHeight() - y - 3;
  m_MouseRect = wxRect(x, y, w, h);

  m_MouseAxisStart = m_MouseRect.GetHeight() / 3;
  m_MouseAxisEnd = m_MouseRect.GetHeight() / 3 * 2;

  m_Font.SetName(m_FontName);
  m_Font.SetPoints(m_FontSize);
  m_IsLevelColumn = true;
  m_PercentHeight = 12;
  // Up to three lines, so the columns of a row are aligned with each other
  m_LabelHeight = std::clamp(m_BoundingRect.GetHeight() - 49, 12, 38);
  m_ShownLabelHeight = m_LabelHeight;
}

void GOGUIEnclosure::Load(GOConfigReader &cfg, wxString group) {
  GOGUIControl::Load(cfg, group);

  unsigned bitmap_count = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("BitmapCount"),
    1,
    128,
    false,
    16); // Allowed number of bitmaps is 1 to 128 (not 127... Midi pedals can
         // give a value from 0 to 127, making 128 levels)
  wxChar style = wxT('A')
    + cfg.ReadInteger(ODFSetting, group, wxT("EnclosureStyle"), 1, 4, false, 1)
    - 1;

  bool hasOwnBitmaps = false;

  for (unsigned i = 1; i <= bitmap_count; i++) {
    const wxString defaultBitmap
      = wxString::Format(wxT(GOBitmapPrefix "enclosure%c%02d"), style, i - 1);
    wxString bitmap = cfg.ReadStringTrim(
      ODFSetting,
      group,
      wxString::Format(wxT("Bitmap%03d"), i),
      false,
      defaultBitmap);

    if (bitmap != defaultBitmap)
      hasOwnBitmaps = true;
    wxString mask = cfg.ReadStringTrim(
      ODFSetting,
      group,
      wxString::Format(wxT("Mask%03d"), i),
      false,
      wxEmptyString);
    m_Bitmaps.emplace_back();
    m_Bitmaps.back().SetSourceImage(p_panel->LoadImage(bitmap, mask));
  }

  for (unsigned i = 1; i < m_Bitmaps.size(); i++)
    if (
      m_Bitmaps[0].GetSourceWidth() != m_Bitmaps[i].GetSourceWidth()
      || m_Bitmaps[0].GetSourceHeight() != m_Bitmaps[i].GetSourceHeight())
      throw wxString::Format(
        _("bitmap size does not match for '%s'"), group.c_str());

  int x, y, w, h;

  x = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("PositionX"),
    0,
    p_metrics->GetScreenWidth(),
    false,
    -1);
  y = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("PositionY"),
    0,
    p_metrics->GetScreenHeight(),
    false,
    -1);
  w = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("Width"),
    1,
    p_metrics->GetScreenWidth(),
    false,
    m_Bitmaps[0].GetSourceWidth());
  h = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("Height"),
    1,
    p_metrics->GetScreenHeight(),
    false,
    m_Bitmaps[0].GetSourceHeight());
  m_BoundingRect = wxRect(x, y, w, h);

  m_TileOffsetX = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TileOffsetX"),
    0,
    m_Bitmaps[0].GetSourceWidth() - 1,
    false,
    0);
  m_TileOffsetY = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TileOffsetY"),
    0,
    m_Bitmaps[0].GetSourceHeight() - 1,
    false,
    0);

  m_TextColor = logicalToWxColour(cfg.ReadColor(
    ODFSetting, group, wxT("DispLabelColour"), false, wxT("White")));
  m_FontSize = cfg.ReadFontSize(
    ODFSetting, group, wxT("DispLabelFontSize"), false, wxT("7"));
  m_FontName = cfg.ReadStringTrim(
    ODFSetting, group, wxT("DispLabelFontName"), false, wxT(""));
  m_Text = cfg.ReadString(
    ODFSetting, group, wxT("DispLabelText"), false, m_enclosure->GetName());

  x = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TextRectLeft"),
    0,
    m_BoundingRect.GetWidth() - 1,
    false,
    0);
  y = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TextRectTop"),
    0,
    m_BoundingRect.GetHeight() - 1,
    false,
    0);
  w = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TextRectWidth"),
    1,
    m_BoundingRect.GetWidth() - x,
    false,
    m_BoundingRect.GetWidth() - x);
  h = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TextRectHeight"),
    1,
    m_BoundingRect.GetHeight() - y,
    false,
    m_BoundingRect.GetHeight() - y);
  m_TextRect = wxRect(x, y, w, h);
  m_TextWidth = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("TextBreakWidth"),
    0,
    m_TextRect.GetWidth(),
    false,
    m_TextRect.GetWidth());

  x = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseRectLeft"),
    0,
    m_BoundingRect.GetWidth() - 1,
    false,
    0);
  y = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseRectTop"),
    0,
    m_BoundingRect.GetHeight() - 1,
    false,
    13);
  w = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseRectWidth"),
    1,
    m_BoundingRect.GetWidth() - x,
    false,
    m_BoundingRect.GetWidth() - x);
  h = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseRectHeight"),
    1,
    m_BoundingRect.GetHeight() - y,
    false,
    m_BoundingRect.GetHeight() - y - 3);
  m_MouseRect = wxRect(x, y, w, h);

  m_MouseAxisStart = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseAxisStart"),
    0,
    m_MouseRect.GetHeight(),
    false,
    m_MouseRect.GetHeight() / 3);
  m_MouseAxisEnd = cfg.ReadInteger(
    ODFSetting,
    group,
    wxT("MouseAxisEnd"),
    m_MouseAxisStart,
    m_MouseRect.GetHeight(),
    false,
    m_MouseRect.GetHeight() / 3 * 2);

  m_Font.SetName(m_FontName);
  m_Font.SetPoints(m_FontSize);
  m_IsLevelColumn = !hasOwnBitmaps;
  m_PercentHeight = std::max(9, m_BoundingRect.GetHeight() / 5);
  m_LabelHeight = m_PercentHeight;
  m_ShownLabelHeight = m_LabelHeight;
}

void GOGUIEnclosure::Layout() {
  SetPositionIfUnset(p_layout->GetEnclosureX(this), p_layout->GetEnclosureY());

  m_TextRect.Offset(m_BoundingRect.GetX(), m_BoundingRect.GetY());
  m_MouseRect.Offset(m_BoundingRect.GetX(), m_BoundingRect.GetY());
}

void GOGUIEnclosure::PrepareDraw(double scale, GOBitmap *background) {
  for (unsigned i = 0; i < m_Bitmaps.size(); i++)
    m_Bitmaps[i].BuildTileBitmap(
      scale, m_BoundingRect, m_TileOffsetX, m_TileOffsetY, background);
}

static unsigned value_to_percent(unsigned value) {
  return (value * 100 + GOEnclosure::MAX_MIDI_VALUE / 2)
    / GOEnclosure::MAX_MIDI_VALUE;
}

wxRect GOGUIEnclosure::GetLevelColumnRect() const {
  const wxRect &b = m_BoundingRect;
  const int colW = std::max(8, b.GetWidth() / 3);
  const int colTop = b.GetY() + m_ShownLabelHeight + m_PercentHeight + 2;
  const int colH = std::max(b.GetBottom() - 2 - colTop, 3);

  return wxRect(b.GetX() + (b.GetWidth() - colW) / 2, colTop, colW, colH);
}

void GOGUIEnclosure::DrawLevelColumn(GODC &dc) {
  const wxRect &b = m_BoundingRect;
  const unsigned value = m_enclosure->GetEnclosureValue();
  // a long label may take the place of the column, except the last quarter
  const int maxLabelHeight = std::max(
    m_LabelHeight, b.GetHeight() - m_PercentHeight - b.GetHeight() / 4 - 5);

  dc.FillRect(b, wxColour(0x18, 0x18, 0x18));
  m_ShownLabelHeight = m_LabelHeight;
  if (m_TextWidth) {
    const int labelHeight = dc.DrawFittedText(
      m_Text,
      wxRect(b.GetX() + 1, b.GetY() + 1, b.GetWidth() - 2, maxLabelHeight),
      m_TextColor,
      m_Font);

    m_ShownLabelHeight
      = std::clamp(labelHeight + 1, m_LabelHeight, maxLabelHeight + 1);
  }
  dc.DrawText(
    wxString::Format(wxT("%u%%"), value_to_percent(value)),
    wxRect(
      b.GetX(), b.GetY() + m_ShownLabelHeight, b.GetWidth(), m_PercentHeight),
    wxColour(0xFF, 0xD7, 0x70),
    m_Font,
    b.GetWidth(),
    true);

  const wxRect col = GetLevelColumnRect();
  const int fillH = (col.GetHeight() - 2) * value / GOEnclosure::MAX_MIDI_VALUE;

  dc.FillRect(col, wxColour(0x40, 0x40, 0x40));
  if (fillH > 0)
    dc.FillRect(
      wxRect(
        col.GetX() + 1, col.GetBottom() - fillH, col.GetWidth() - 2, fillH),
      wxColour(0xE0, 0xA0, 0x30));
  dc.DrawFrame(col, wxColour(0x90, 0x90, 0x90), 1);
}

void GOGUIEnclosure::Draw(GODC &dc) {
  if (m_IsLevelColumn)
    DrawLevelColumn(dc);
  else {
    GOBitmap &bmp = m_Bitmaps
      [((m_Bitmaps.size() - 1) * m_enclosure->GetEnclosureValue())
       / GOEnclosure::MAX_MIDI_VALUE];
    dc.DrawBitmap(bmp, m_BoundingRect);

    if (m_TextWidth)
      dc.DrawText(
        wxString::Format(
          wxT("%s %u%%"),
          m_Text,
          value_to_percent(m_enclosure->GetEnclosureValue())),
        m_TextRect,
        m_TextColor,
        m_Font,
        m_TextWidth,
        true);
  }

  GOGUIControl::Draw(dc);
}

bool GOGUIEnclosure::HandleMousePress(
  int x, int y, bool right, GOGUIMouseState &state) {
  if (!m_BoundingRect.Contains(x, y))
    return false;
  if (HandleMidiConfig(right))
    return true;
  else {
    unsigned value;
    // the whole level column control reacts; the column itself is the scale
    if (!(m_IsLevelColumn ? m_BoundingRect : m_MouseRect).Contains(x, y))
      return false;
    // linear: the top of the scale is fully open, the bottom is closed.
    // A few pixels at both ends snap to the end values.
    const int margin = m_IsLevelColumn ? 1 : 3;
    const wxRect scale = m_IsLevelColumn ? GetLevelColumnRect() : m_MouseRect;
    const int top = scale.GetY() + margin;
    const int bottom = scale.GetBottom() - margin;
    const int h = std::max(bottom - top, 1);

    y = std::clamp(y - top, 0, h);
    value = (unsigned)((h - y) * GOEnclosure::MAX_MIDI_VALUE / h);

    if (state.GetControl() == this && state.GetIndex() == value)
      return true;
    state.SetControl(this);
    state.SetIndex(value);

    m_enclosure->SetEnclosureValue(value);
    return true;
  }
}

bool GOGUIEnclosure::HandleMouseScroll(int x, int y, int amount) {
  if (!m_BoundingRect.Contains(x, y) || !amount)
    return false;
  m_enclosure->Scroll(amount > 0);
  return true;
}
