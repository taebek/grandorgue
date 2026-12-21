/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GODC.h"

#include <algorithm>
#include <cmath>

#include <wx/arrstr.h>
#include <wx/brush.h>
#include <wx/control.h>
#include <wx/dc.h>
#include <wx/pen.h>

#include "GOBitmap.h"
#include "GOFont.h"

GODC::GODC(wxDC *dc, double scale, double fontScale)
  : m_DC(dc), m_Scale(scale), m_FontScale(fontScale) {}

wxRect GODC::ScaleRect(const wxRect &rect) {
  return wxRect(
    rect.GetX() * m_Scale + 0.5,
    rect.GetY() * m_Scale + 0.5,
    rect.GetWidth() * m_Scale + 0.5,
    rect.GetHeight() * m_Scale + 0.5);
}

void GODC::DrawBitmap(GOBitmap &bitmap, const wxRect &target) {
  const wxBitmap *pBitmap = bitmap.GetResultBitmap();

  if (pBitmap) {
    unsigned xpos = target.GetX() * m_Scale + 0.5;
    unsigned ypos = target.GetY() * m_Scale + 0.5;

    m_DC->DrawBitmap(*pBitmap, xpos, ypos, true);
  }
}

wxString GODC::WrapText(const wxString &string, unsigned width) {
  wxString str, line, work;
  wxCoord cx, cy;

  /* string.Length() + 1 iterations */
  for (unsigned i = 0; i <= string.Length(); i++) {
    bool maybreak = false;
    if (string[i] == wxT(' ') || string[i] == wxT('\n')) {
      if (work.length() < 2)
        maybreak = false;
      else
        maybreak = true;
    }
    if (maybreak || i == string.Length()) {
      if (!work.Length())
        continue;
      m_DC->GetTextExtent(line + wxT(' ') + work, &cx, &cy);
      if (cx > (int)width) {
        if (!str.Length())
          str = line;
        else
          str = str + wxT('\n') + line;
        line = wxT("");
      }

      if (!line.Length())
        line = work;
      else
        line = line + wxT(' ') + work;

      work = wxT("");
    } else {
      if (string[i] == wxT(' ') || string[i] == wxT('\n')) {
        if (work.Length() && work[work.Length() - 1] != wxT(' '))
          work += wxT(' ');
      } else
        work += string[i];
    }
  }
  if (!str.Length())
    str = line;
  else
    str = str + wxT('\n') + line;
  return str;
}

void GODC::DrawFrame(
  const wxRect &rect, const wxColour &color, unsigned width) {
  const wxRect r = ScaleRect(rect);
  const int w = std::max(1, (int)(width * m_Scale + 0.5));

  m_DC->SetPen(*wxTRANSPARENT_PEN);
  m_DC->SetBrush(wxBrush(color));
  m_DC->DrawRectangle(r.GetX(), r.GetY(), r.GetWidth(), w);
  m_DC->DrawRectangle(r.GetX(), r.GetY() + r.GetHeight() - w, r.GetWidth(), w);
  m_DC->DrawRectangle(r.GetX(), r.GetY(), w, r.GetHeight());
  m_DC->DrawRectangle(r.GetX() + r.GetWidth() - w, r.GetY(), w, r.GetHeight());
}

void GODC::FillRect(const wxRect &rect, const wxColour &color) {
  const wxRect r = ScaleRect(rect);

  m_DC->SetPen(*wxTRANSPARENT_PEN);
  m_DC->SetBrush(wxBrush(color));
  m_DC->DrawRectangle(r);
}

void GODC::DrawText(
  const wxString &text,
  const wxRect &rect,
  const wxColour &color,
  GOFont &font,
  unsigned text_width,
  bool align_top) {
  m_DC->SetTextForeground(color);
  m_DC->SetFont(font.GetFont(m_Scale * m_FontScale));
  m_DC->DrawLabel(
    WrapText(text, m_Scale * text_width),
    ScaleRect(rect),
    (align_top ? 0 : wxALIGN_CENTER_VERTICAL) | wxALIGN_CENTER_HORIZONTAL);
}

int GODC::DrawFittedText(
  const wxString &text,
  const wxRect &rect,
  const wxColour &color,
  const GOFont &font) {
  static constexpr unsigned MIN_POINTS = 6;

  const wxRect r = ScaleRect(rect);
  GOFont fittedFont = font;
  wxString wrapped;
  wxSize size;
  bool isFit = false;

  for (unsigned points = font.GetPoints(); !isFit && points > 0;) {
    fittedFont.SetPoints(points);
    m_DC->SetFont(fittedFont.GetFont(m_Scale * m_FontScale));
    wrapped = WrapText(text, r.GetWidth());
    size = m_DC->GetMultiLineTextExtent(wrapped);
    isFit
      = size.GetWidth() <= r.GetWidth() && size.GetHeight() <= r.GetHeight();
    points = points > MIN_POINTS ? points - 1 : 0;
  }
  if (!isFit) {
    const wxArrayString lines = wxSplit(wrapped, wxT('\n'), wxT('\0'));
    const unsigned nMaxLines
      = std::max(1, r.GetHeight() / std::max(1, m_DC->GetCharHeight()));
    const unsigned nLines = std::min(nMaxLines, (unsigned)lines.GetCount());

    wrapped.Clear();
    for (unsigned lineI = 0; lineI < nLines; lineI++) {
      wxString line = lines[lineI];

      if (lineI)
        wrapped += wxT('\n');
      // the last visible line takes the rest of the text
      if (lineI + 1 == nLines)
        for (unsigned n = lines.GetCount(), i = nLines; i < n; i++)
          line += wxT(' ') + lines[i];
      wrapped
        += wxControl::Ellipsize(line, *m_DC, wxELLIPSIZE_END, r.GetWidth());
    }
    size = m_DC->GetMultiLineTextExtent(wrapped);
  }
  m_DC->SetTextForeground(color);
  m_DC->DrawLabel(wrapped, r, wxALIGN_TOP | wxALIGN_CENTER_HORIZONTAL);
  return (int)std::ceil(size.GetHeight() / m_Scale);
}
