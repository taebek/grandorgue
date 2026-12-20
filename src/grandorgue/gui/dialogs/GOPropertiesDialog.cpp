/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2025 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOPropertiesDialog.h"

#include <algorithm>
#include <map>
#include <math.h>
#include <vector>

#include <wx/sizer.h>
#include <wx/statline.h>

#include "model/GORank.h"
#include "model/GOSoundingPipe.h"
#include "sound/playing/GOSoundAudioSection.h"

#include "GOOrganController.h"

class wxStaticLink : public wxStaticText {
private:
  wxString m_url;

  void OnClick(wxMouseEvent &event);

public:
  wxStaticLink(wxWindow *parent, const wxString &label, const wxString &url);
  DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(wxStaticLink, wxStaticText)
EVT_LEFT_UP(wxStaticLink::OnClick)
END_EVENT_TABLE()

wxStaticLink::wxStaticLink(
  wxWindow *parent, const wxString &label, const wxString &url)
  : wxStaticText(parent, wxID_ANY, label) {
  SetForegroundColour(*wxBLUE);
  wxFont font = GetFont();
  font.SetWeight(wxFONTWEIGHT_BOLD);
  font.SetUnderlined(true);
  SetFont(font);
  SetCursor(wxCursor(wxCURSOR_HAND));
  SetToolTip(url);
  m_url = url;
}

void wxStaticLink::OnClick(wxMouseEvent &event) {
  ::wxLaunchDefaultBrowser(m_url);
}

wxStaticText *GOPropertiesText(wxWindow *parent, int title, wxString text) {
  wxStaticText *item = new wxStaticText(parent, wxID_ANY, text);

  if (title <= 0) {
    wxFont font = item->GetFont();
    font.SetWeight(wxFONTWEIGHT_BOLD);
    item->SetFont(font);
  }
  if (title < 0)
    item->SetForegroundColour(*wxRED);
  if (title)
    item->Wrap(abs(title));
  return item;
}

bool GOPropertiesTest(const wxString &what) {
  return !what.IsEmpty() && what.CmpNoCase(wxT("fictional"))
    && what.CmpNoCase(wxT("unknown")) && what.CmpNoCase(wxT("none"))
    && what.CmpNoCase(wxT("N/A"));
}

namespace {

/** The properties of the loaded samples of the organ, see Collect() */
struct GOSampleSetInfo {
  unsigned m_RankCount = 0;
  unsigned m_PipeCount = 0;
  unsigned m_AttackCount = 0;
  unsigned m_ReleaseCount = 0;
  unsigned m_MonoCount = 0;
  unsigned m_StereoCount = 0;
  unsigned m_CompressedCount = 0;
  unsigned m_MinLoadedBits = 0;
  unsigned m_MaxLoadedBits = 0;
  double m_TotalSeconds = 0;
  // sample rate -> number of sections
  std::map<unsigned, unsigned> m_SampleRates;
  // bits of the wave file (negative for float) -> number of sections
  std::map<int, unsigned> m_FileFormats;
  // peak levels of the non silent attack sections, as fractions of FS
  std::vector<float> m_AttackPeaks;

  void AddSection(const GOSoundAudioSection *pSection, bool isAttack);
  void Collect(GOOrganController &organController);

  unsigned GetSectionCount() const { return m_AttackCount + m_ReleaseCount; }
};

void GOSampleSetInfo::AddSection(
  const GOSoundAudioSection *pSection, bool isAttack) {
  if (!pSection || !pSection->GetSampleRate())
    return;

  const unsigned loadedBits = pSection->GetBitsPerSample();
  const unsigned fileBits = pSection->GetFileBitsPerSample();

  if (isAttack) {
    m_AttackCount++;
    if (!pSection->IsEssentiallySilent())
      m_AttackPeaks.push_back(pSection->GetPeakLevel());
  } else
    m_ReleaseCount++;
  if (pSection->GetChannels() == 1)
    m_MonoCount++;
  else
    m_StereoCount++;
  if (pSection->IsCompressed())
    m_CompressedCount++;
  if (!m_MinLoadedBits || loadedBits < m_MinLoadedBits)
    m_MinLoadedBits = loadedBits;
  m_MaxLoadedBits = std::max(m_MaxLoadedBits, loadedBits);
  m_TotalSeconds += pSection->GetLength() / (double)pSection->GetSampleRate();
  m_SampleRates[pSection->GetSampleRate()]++;
  if (fileBits)
    m_FileFormats[pSection->IsFileFloat() ? -(int)fileBits : (int)fileBits]++;
}

void GOSampleSetInfo::Collect(GOOrganController &organController) {
  for (unsigned rankI = 0; rankI < organController.GetRankCount(); rankI++) {
    const GORank *pRank = organController.GetRank(rankI);
    bool hasSoundingPipes = false;

    for (unsigned pipeI = 0; pipeI < pRank->GetPipeCount(); pipeI++) {
      const GOSoundingPipe *pPipe
        = dynamic_cast<const GOSoundingPipe *>(pRank->GetPipe(pipeI));

      if (pPipe) {
        const GOSoundProvider &provider = pPipe->GetSoundProvider();

        hasSoundingPipes = true;
        m_PipeCount++;
        for (unsigned i = 0; i < provider.GetAttackCount(); i++)
          AddSection(provider.GetAttackSection(i), true);
        for (unsigned i = 0; i < provider.GetReleaseCount(); i++)
          AddSection(provider.GetReleaseSection(i), false);
      }
    }
    if (hasSoundingPipes)
      m_RankCount++;
  }
}

/**
 * Formats the keys of a map with their counts, e.g. "48000 Hz (10), 44100 Hz
 * (2)". When there is only one key, the count is omitted.
 */
template <typename KeyT>
wxString format_distribution(
  const std::map<KeyT, unsigned> &distribution,
  wxString (*formatKey)(KeyT key)) {
  std::vector<std::pair<KeyT, unsigned>> items(
    distribution.begin(), distribution.end());
  wxString res;

  // the most frequent first
  std::stable_sort(items.begin(), items.end(), [](auto &a, auto &b) {
    return a.second > b.second;
  });
  for (const auto &item : items) {
    if (!res.IsEmpty())
      res += wxT(", ");
    res += formatKey(item.first);
    if (items.size() > 1)
      res += wxString::Format(wxT(" (%u)"), item.second);
  }
  return res;
}

wxString format_sample_rate(unsigned rate) {
  return wxString::Format(_("%u Hz"), rate);
}

wxString format_file_bits(int bits) {
  return bits < 0 ? wxString::Format(_("%d bit float"), -bits)
                  : wxString::Format(_("%d bit"), bits);
}

wxString format_level(float level) {
  return level > 0 ? wxString::Format(_("%.1f dBFS"), 20.0f * log10f(level))
                   : wxString(_("silent"));
}

wxString format_duration(double seconds) {
  const unsigned long total = (unsigned long)(seconds + 0.5);

  return wxString::Format(
    wxT("%lu:%02lu:%02lu"), total / 3600, (total / 60) % 60, total % 60);
}

} // namespace

GOPropertiesDialog::GOPropertiesDialog(
  GOOrganController *organController, wxWindow *win)
  : wxDialog(win, wxID_ANY, (wxString)_("Organ Properties")),
    m_OrganController(organController) {
  wxASSERT(organController);
  wxBoxSizer *topSizer = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *sizer = new wxBoxSizer(wxVERTICAL);

  sizer->Add(GOPropertiesText(this, 0, _("Title")), 0);
  sizer->Add(
    GOPropertiesText(this, 300, m_OrganController->GetOrganName()),
    0,
    wxLEFT,
    10);
  if (GOPropertiesTest(m_OrganController->GetChurchAddress())) {
    sizer->Add(GOPropertiesText(this, 0, _("Address")), 0, wxTOP, 5);
    sizer->Add(
      GOPropertiesText(this, 300, m_OrganController->GetChurchAddress()),
      0,
      wxLEFT,
      10);
  }
  if (GOPropertiesTest(m_OrganController->GetOrganBuilder())) {
    sizer->Add(GOPropertiesText(this, 0, _("Builder")), 0, wxTOP, 5);
    sizer->Add(
      GOPropertiesText(this, 300, m_OrganController->GetOrganBuilder()),
      0,
      wxLEFT,
      10);
  }
  if (GOPropertiesTest(m_OrganController->GetOrganBuildDate())) {
    sizer->Add(GOPropertiesText(this, 0, _("Build Date")), 0, wxTOP, 5);
    sizer->Add(
      GOPropertiesText(this, 300, m_OrganController->GetOrganBuildDate()),
      0,
      wxLEFT,
      10);
  }
  if (GOPropertiesTest(m_OrganController->GetRecordingDetails())) {
    sizer->Add(GOPropertiesText(this, 0, _("Recording Details")), 0, wxTOP, 5);
    sizer->Add(
      GOPropertiesText(this, 300, m_OrganController->GetRecordingDetails()),
      0,
      wxLEFT,
      10);
  }
  if (GOPropertiesTest(m_OrganController->GetOrganComments())) {
    sizer->Add(GOPropertiesText(this, 0, _("Other Comments")), 0, wxTOP, 5);
    sizer->Add(
      GOPropertiesText(this, 300, m_OrganController->GetOrganComments()),
      0,
      wxLEFT,
      10);
  }

  AddSampleSetInfo(sizer);

  if (!m_OrganController->GetInfoFilename().IsEmpty())
    sizer->Add(
      new wxStaticLink(
        this, _("More Information"), m_OrganController->GetInfoFilename()),
      0,
      wxTOP | wxALIGN_CENTER_HORIZONTAL,
      5);
  topSizer->Add(sizer, 0, wxALL, 10);
  topSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
  topSizer->Add(CreateButtonSizer(wxOK), 0, wxALL | wxEXPAND, 10);

  sizer->Add(
    GOPropertiesText(this, 0, _("Allocated sample memory")), 0, wxTOP, 5);
  float size, size1;
  size1 = m_OrganController->GetMemoryPool().GetAllocSize() / (1024.0 * 1024.0);
  size
    = m_OrganController->GetMemoryPool().GetMemoryLimit() / (1024.0 * 1024.0);
  if (m_OrganController->GetMemoryPool().GetMemoryLimit() > 0)
    sizer->Add(
      GOPropertiesText(
        this, 0, wxString::Format(_("%.3f MB of %.3f MB"), size1, size)),
      0,
      wxTOP,
      5);
  else
    sizer->Add(
      GOPropertiesText(
        this, 0, wxString::Format(_("%.3f MB (not limited)"), size1)),
      0,
      wxTOP,
      5);

  sizer->Add(
    GOPropertiesText(this, 0, _("Mapped memory of the cache")), 0, wxTOP, 5);
  size = m_OrganController->GetMemoryPool().GetMappedSize() / (1024.0 * 1024.0);
  sizer->Add(
    GOPropertiesText(this, 0, wxString::Format(_("%.3f MB"), size)),
    0,
    wxTOP,
    5);

  sizer->Add(GOPropertiesText(this, 0, _("Memory pool size")), 0, wxTOP, 5);
  size1 = m_OrganController->GetMemoryPool().GetPoolUsage() / (1024.0 * 1024.0);
  size = m_OrganController->GetMemoryPool().GetPoolSize() / (1024.0 * 1024.0);
  sizer->Add(
    GOPropertiesText(
      this, 0, wxString::Format(_("%.3f MB of %.3f MB"), size1, size)),
    0,
    wxTOP,
    5);

  sizer->Add(GOPropertiesText(this, 0, _("ODF Path")), 0, wxTOP, 5);
  sizer->Add(
    GOPropertiesText(this, 300, m_OrganController->GetOrganPathInfo()),
    0,
    wxLEFT,
    10);

  SetSizer(topSizer);
  topSizer->Fit(this);
}

void GOPropertiesDialog::AddSampleSetInfo(wxSizer *sizer) {
  GOSampleSetInfo info;

  info.Collect(*m_OrganController);

  wxFlexGridSizer *grid = new wxFlexGridSizer(2, 2, 10);
  auto addRow = [this, grid](const wxString &label, const wxString &value) {
    grid->Add(new wxStaticText(this, wxID_ANY, label));
    grid->Add(GOPropertiesText(this, 300, value));
  };

  addRow(
    _("Ranks and pipes:"),
    wxString::Format(
      _("%u ranks, %u sounding pipes"), info.m_RankCount, info.m_PipeCount));
  if (info.GetSectionCount()) {
    addRow(
      _("Loaded samples:"),
      wxString::Format(
        _("%u attacks, %u releases"), info.m_AttackCount, info.m_ReleaseCount));
    addRow(
      _("Sample rate:"),
      format_distribution(info.m_SampleRates, format_sample_rate));
    if (!info.m_FileFormats.empty())
      addRow(
        _("Bit depth of the files:"),
        format_distribution(info.m_FileFormats, format_file_bits));

    wxString loaded = info.m_MinLoadedBits == info.m_MaxLoadedBits
      ? wxString::Format(_("%u bit"), info.m_MaxLoadedBits)
      : wxString::Format(
          _("%u-%u bit"), info.m_MinLoadedBits, info.m_MaxLoadedBits);

    if (info.m_CompressedCount)
      loaded += info.m_CompressedCount == info.GetSectionCount()
        ? wxString(_(", compressed"))
        : wxString::Format(
            _(", %u samples compressed"), info.m_CompressedCount);
    addRow(_("Bit depth in memory:"), loaded);

    wxString channels;

    if (!info.m_StereoCount)
      channels = _("mono");
    else if (!info.m_MonoCount)
      channels = _("stereo");
    else
      channels = wxString::Format(
        _("%u stereo, %u mono"), info.m_StereoCount, info.m_MonoCount);
    addRow(_("Channels:"), channels);
    addRow(
      _("Total length of the samples:"), format_duration(info.m_TotalSeconds));
  }
  if (!info.m_AttackPeaks.empty()) {
    std::vector<float> &peaks = info.m_AttackPeaks;
    const auto median = peaks.begin() + peaks.size() / 2;

    std::nth_element(peaks.begin(), median, peaks.end());

    const float medianPeak = *median;
    const float maxPeak = *std::max_element(peaks.begin(), peaks.end());

    addRow(
      _("Recording level (attack peaks):"),
      wxString::Format(
        _("loudest %s, median %s"),
        format_level(maxPeak),
        format_level(medianPeak)));
  }

  const GOPipeConfig &config
    = m_OrganController->GetRootPipeConfigNode().GetPipeConfig();

  addRow(
    _("Organ amplitude:"),
    wxString::Format(
      _("%.0f%% (ODF: %.0f%%)"),
      config.GetAmplitude(),
      config.GetDefaultAmplitude()));
  addRow(
    _("Organ gain:"),
    wxString::Format(
      _("%+.1f dB (ODF: %+.1f dB)"),
      config.GetGain(),
      config.GetDefaultGain()));

  sizer->Add(GOPropertiesText(this, 0, _("Sample Set")), 0, wxTOP, 5);
  sizer->Add(grid, 0, wxLEFT, 10);
}
