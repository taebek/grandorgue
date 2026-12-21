/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GODC_H
#define GODC_H

#include <wx/string.h>

class GOBitmap;
class GOFont;
class wxDC;
class wxColour;
class wxRect;

class GODC {
private:
  wxDC *m_DC;
  double m_Scale;
  double m_FontScale;

  wxString WrapText(const wxString &string, unsigned width);

public:
  GODC(wxDC *dc, double scale, double fontScale);

  void DrawBitmap(GOBitmap &bitmap, const wxRect &target);

  /**
   * Draws a rectangular frame. The inner part of the rectangle is not touched
   * @param rect the outer bounds of the frame (not scaled)
   * @param color the color of the frame
   * @param width the width of the frame lines (not scaled)
   */
  void DrawFrame(const wxRect &rect, const wxColour &color, unsigned width);

  /**
   * Fills a rectangle with a solid color
   * @param rect the rectangle (not scaled)
   * @param color the fill color
   */
  void FillRect(const wxRect &rect, const wxColour &color);
  void DrawText(
    const wxString &text,
    const wxRect &rect,
    const wxColour &color,
    GOFont &font,
    unsigned text_width,
    bool top = false);

  /**
   * Draws a top aligned and horizontally centred text that never leaves the
   * rectangle. The text is wrapped at spaces. If it still does not fit, a
   * smaller font is tried, and then the rest of the text is replaced with an
   * ellipsis
   * @param text the text to draw
   * @param rect the bounds of the text (not scaled)
   * @param color the color of the text
   * @param font the preferred font
   * @return the height occupied by the text (not scaled)
   */
  int DrawFittedText(
    const wxString &text,
    const wxRect &rect,
    const wxColour &color,
    const GOFont &font);

  wxRect ScaleRect(const wxRect &rect);
};

#endif
