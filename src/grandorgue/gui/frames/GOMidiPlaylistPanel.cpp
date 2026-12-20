/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOMidiPlaylistPanel.h"

#include <algorithm>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/dnd.h>
#include <wx/file.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textfile.h>

#include "config/GOConfig.h"
#include "midi/GOMidiPlayer.h"

#include "GOTime.h"

// the separator of the file paths in the settings. Not allowed in file names
static const wxChar CONFIG_SEPARATOR = wxT('|');
// the column of the number and the playing marker
static constexpr long COL_NUMBER = 0;
static constexpr long COL_NAME = 1;
static constexpr long COL_FOLDER = 2;

static bool is_midi_file(const wxString &path) {
  const wxString ext = wxFileName(path).GetExt().Lower();

  return ext == wxT("mid") || ext == wxT("midi");
}

static bool is_playlist_file(const wxString &path) {
  const wxString ext = wxFileName(path).GetExt().Lower();

  return ext == wxT("m3u") || ext == wxT("m3u8");
}

static wxString format_time(GOTime ms) {
  const long secs = (ms / 1000).ToLong();

  return wxString::Format(
    wxT("%ld:%02ld:%02ld"), secs / 3600, (secs / 60) % 60, secs % 60);
}

/**
 * Reads the MIDI files of a playlist file (.m3u or .m3u8). Relative paths are
 * relative to the folder of the playlist file
 */
static wxArrayString read_playlist_file(const wxString &listPath) {
  wxArrayString paths;
  wxTextFile file;

  // .m3u8 is always UTF-8, a .m3u may be either UTF-8 or in the local encoding
  if (!file.Open(listPath, wxConvUTF8) || file.GetLineCount() == 0)
    file.Open(listPath, wxConvLocal);
  if (file.IsOpened()) {
    const wxString baseDir = wxFileName(listPath).GetPath();

    for (size_t lineI = 0; lineI < file.GetLineCount(); lineI++) {
      wxString line = file.GetLine(lineI);

      if (lineI == 0 && line.StartsWith(wxString(L"\uFEFF"))) // BOM
        line.Remove(0, 1);
      line.Trim(true).Trim(false);
      if (!line.IsEmpty() && !line.StartsWith(wxT("#"))) {
        wxFileName fn(line);

        if (fn.IsRelative())
          fn.MakeAbsolute(baseDir);
        if (is_midi_file(fn.GetFullPath()))
          paths.Add(fn.GetFullPath());
      }
    }
  }
  return paths;
}

/** Accepts MIDI files and playlist files dropped onto the list */
class GOMidiPlaylistDropTarget : public wxFileDropTarget {
private:
  GOMidiPlaylistPanel &r_panel;

public:
  GOMidiPlaylistDropTarget(GOMidiPlaylistPanel &panel) : r_panel(panel) {}

  bool OnDropFiles(
    wxCoord x, wxCoord y, const wxArrayString &filenames) override {
    r_panel.DropFiles(filenames, wxPoint(x, y));
    return true;
  }
};

GOMidiPlaylistPanel::GOMidiPlaylistPanel(
  wxWindow *parent, GOConfig &config, GOMidiPlaylistHost &host)
  : wxPanel(parent, wxID_ANY),
    r_config(config),
    r_host(host),
    m_NextId(1),
    m_CurrentId(0),
    m_IsCurrentStarted(false),
    m_IsBusy(false),
    m_ShownCurrentIndex(-2),
    m_ShownIsPaused(false),
    m_timer(this) {
  wxBoxSizer *const topSizer = new wxBoxSizer(wxVERTICAL);

  p_list = new wxListView(
    this,
    wxID_ANY,
    wxDefaultPosition,
    wxSize(560, 260),
    wxLC_REPORT | wxBORDER_SUNKEN);
  p_list->AppendColumn(wxT("#"), wxLIST_FORMAT_RIGHT, FromDIP(56));
  p_list->AppendColumn(_("MIDI file"), wxLIST_FORMAT_LEFT, FromDIP(260));
  p_list->AppendColumn(_("Folder"), wxLIST_FORMAT_LEFT, FromDIP(300));
  p_list->SetDropTarget(new GOMidiPlaylistDropTarget(*this));
  topSizer->Add(p_list, 1, wxEXPAND | wxALL, FromDIP(4));

  const int gap = FromDIP(4);
  wxBoxSizer *const editSizer = new wxBoxSizer(wxHORIZONTAL);
  wxButton *const addButton = new wxButton(this, wxID_ANY, _("&Add..."));

  p_RemoveButton = new wxButton(this, wxID_ANY, _("&Remove"));
  p_UpButton = new wxButton(this, wxID_ANY, _("Move &up"));
  p_DownButton = new wxButton(this, wxID_ANY, _("Move &down"));

  wxButton *const clearButton = new wxButton(this, wxID_ANY, _("&Clear"));
  wxButton *const openButton = new wxButton(this, wxID_ANY, _("&Open list..."));
  wxButton *const saveButton = new wxButton(this, wxID_ANY, _("&Save list..."));

  p_DockButton = new wxButton(this, wxID_ANY, wxEmptyString);
  for (wxButton *pButton :
       {addButton,
        p_RemoveButton,
        p_UpButton,
        p_DownButton,
        clearButton,
        openButton,
        saveButton})
    editSizer->Add(pButton, 0, wxRIGHT, gap);
  editSizer->AddStretchSpacer();
  editSizer->Add(p_DockButton, 0);
  topSizer->Add(editSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

  wxBoxSizer *const playSizer = new wxBoxSizer(wxHORIZONTAL);

  p_PrevButton = new wxButton(this, wxID_ANY, _("&Previous"));
  p_PlayButton = new wxButton(this, wxID_ANY, _("P&lay"));
  p_PauseButton = new wxButton(this, wxID_ANY, _("Pa&use"));
  p_StopButton = new wxButton(this, wxID_ANY, _("S&top"));
  p_NextButton = new wxButton(this, wxID_ANY, _("&Next"));
  for (wxButton *pButton :
       {p_PrevButton, p_PlayButton, p_PauseButton, p_StopButton, p_NextButton})
    playSizer->Add(pButton, 0, wxRIGHT, gap);
  playSizer->AddSpacer(FromDIP(12));
  p_AutoNext = new wxCheckBox(this, wxID_ANY, _("Play the next &file"));
  p_Repeat = new wxCheckBox(this, wxID_ANY, _("R&epeat the list"));
  playSizer->Add(p_AutoNext, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap * 2);
  playSizer->Add(p_Repeat, 0, wxALIGN_CENTER_VERTICAL);
  topSizer->Add(playSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);

  p_status = new wxStaticText(
    this,
    wxID_ANY,
    wxEmptyString,
    wxDefaultPosition,
    wxDefaultSize,
    wxST_NO_AUTORESIZE | wxST_ELLIPSIZE_END);
  topSizer->Add(p_status, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, gap);
  SetSizer(topSizer);

  p_AutoNext->SetValue(r_config.IsMidiPlaylistAutoNext());
  p_Repeat->SetValue(r_config.IsMidiPlaylistRepeat());

  addButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnAdd, this);
  p_RemoveButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnRemove, this);
  p_UpButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnUp, this);
  p_DownButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnDown, this);
  clearButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnClear, this);
  openButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnOpenList, this);
  saveButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnSaveList, this);
  p_DockButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnDock, this);
  p_PrevButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnPrev, this);
  p_PlayButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnPlay, this);
  p_PauseButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnPause, this);
  p_StopButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnStop, this);
  p_NextButton->Bind(wxEVT_BUTTON, &GOMidiPlaylistPanel::OnNext, this);
  p_AutoNext->Bind(wxEVT_CHECKBOX, &GOMidiPlaylistPanel::OnOption, this);
  p_Repeat->Bind(wxEVT_CHECKBOX, &GOMidiPlaylistPanel::OnOption, this);
  p_list->Bind(
    wxEVT_LIST_ITEM_ACTIVATED, &GOMidiPlaylistPanel::OnActivated, this);
  p_list->Bind(
    wxEVT_LIST_ITEM_SELECTED, &GOMidiPlaylistPanel::OnSelectionChanged, this);
  p_list->Bind(
    wxEVT_LIST_ITEM_DESELECTED, &GOMidiPlaylistPanel::OnSelectionChanged, this);
  p_list->Bind(wxEVT_KEY_DOWN, &GOMidiPlaylistPanel::OnListKey, this);
  Bind(wxEVT_TIMER, &GOMidiPlaylistPanel::OnTimer, this);

  LoadFromConfig();
  UpdateDockButton();
  m_timer.Start(250);
}

GOMidiPlaylistPanel::~GOMidiPlaylistPanel() { m_timer.Stop(); }

int GOMidiPlaylistPanel::FindIndex(unsigned id) const {
  if (id)
    for (unsigned entryI = 0; entryI < m_entries.size(); entryI++)
      if (m_entries[entryI].m_id == id)
        return (int)entryI;
  return -1;
}

std::vector<int> GOMidiPlaylistPanel::GetSelectedIndices() const {
  std::vector<int> indices;

  for (long item = p_list->GetFirstSelected(); item >= 0;
       item = p_list->GetNextSelected(item))
    indices.push_back((int)item);
  return indices;
}

GOMidiPlayer *GOMidiPlaylistPanel::GetCurrentPlayer() const {
  GOMidiPlayer *pPlayer = r_host.GetPlaylistPlayer();
  const int index = GetCurrentIndex();

  return pPlayer && index >= 0
      && pPlayer->GetFileName() == m_entries[index].m_path
    ? pPlayer
    : nullptr;
}

void GOMidiPlaylistPanel::SaveToConfig() {
  wxString value;

  for (const Entry &entry : m_entries) {
    if (!value.IsEmpty())
      value += CONFIG_SEPARATOR;
    value += entry.m_path;
  }
  r_config.MidiPlaylistFiles(value);
  r_config.Flush();
}

void GOMidiPlaylistPanel::LoadFromConfig() {
  const wxArrayString paths
    = wxSplit(r_config.MidiPlaylistFiles(), CONFIG_SEPARATOR, 0);

  m_entries.clear();
  for (const wxString &path : paths)
    if (!path.IsEmpty())
      m_entries.push_back({path, m_NextId++});
  RefreshList({});
}

void GOMidiPlaylistPanel::RefreshList(const std::vector<int> &selected) {
  p_list->Freeze();
  p_list->DeleteAllItems();
  for (unsigned entryI = 0; entryI < m_entries.size(); entryI++) {
    const wxFileName fn(m_entries[entryI].m_path);

    p_list->InsertItem(entryI, wxString::Format(wxT("%u"), entryI + 1));
    p_list->SetItem(entryI, COL_NAME, fn.GetName());
    p_list->SetItem(entryI, COL_FOLDER, fn.GetPath());
  }
  for (int index : selected)
    if (index >= 0 && index < (int)m_entries.size())
      p_list->Select(index);
  if (!selected.empty() && selected.front() >= 0)
    p_list->Focus(selected.front());
  p_list->Thaw();
  // the playing marker must be redrawn
  m_ShownCurrentIndex = -2;
  UpdateState();
}

void GOMidiPlaylistPanel::UpdateState() {
  GOMidiPlayer *const pOrganPlayer = r_host.GetPlaylistPlayer();
  GOMidiPlayer *const pPlayer = GetCurrentPlayer();
  const bool isPlaying = pPlayer && pPlayer->IsPlaying();
  const bool isPaused = pPlayer && pPlayer->IsPaused();
  const int currentIndex = isPlaying ? GetCurrentIndex() : -1;

  // the marker of the row being played
  if (currentIndex != m_ShownCurrentIndex || isPaused != m_ShownIsPaused) {
    const wxString marker = isPaused ? wxString(L"\u2016 ")  // ‖
                                     : wxString(L"\u25B6 "); // ▶
    wxFont normalFont = p_list->GetFont();
    wxFont boldFont = normalFont.Bold();

    for (int entryI = 0; entryI < (int)m_entries.size(); entryI++) {
      const bool isCurrent = entryI == currentIndex;
      const wxString number = wxString::Format(wxT("%d"), entryI + 1);

      p_list->SetItemText(entryI, isCurrent ? marker + number : number);
      p_list->SetItemFont(entryI, isCurrent ? boldFont : normalFont);
    }
    if (currentIndex >= 0 && currentIndex != m_ShownCurrentIndex)
      p_list->EnsureVisible(currentIndex);
    m_ShownCurrentIndex = currentIndex;
    m_ShownIsPaused = isPaused;
  }

  // the status line
  wxString status;

  if (!pOrganPlayer)
    status = _("Load an organ to play the playlist");
  else if (isPlaying)
    status = wxString::Format(
      _("%s %d/%u: %s   %s / %s"),
      isPaused ? _("Paused") : _("Playing"),
      currentIndex + 1,
      (unsigned)m_entries.size(),
      wxFileName(pPlayer->GetFileName()).GetName(),
      format_time(pPlayer->GetPositionMs()),
      format_time(pPlayer->GetLengthMs()));
  else if (m_entries.empty())
    status = _("Add MIDI files with the Add button or by dropping them here");
  else
    status = wxString::Format(_("%u MIDI files"), (unsigned)m_entries.size());
  if (status != m_StatusText) {
    m_StatusText = status;
    p_status->SetLabel(status);
  }

  // the buttons
  const bool hasEntries = !m_entries.empty();
  const std::vector<int> selected = GetSelectedIndices();
  const bool canPlay = pOrganPlayer && hasEntries && !m_IsBusy;

  p_PlayButton->Enable(canPlay);
  p_PrevButton->Enable(canPlay);
  p_NextButton->Enable(canPlay);
  p_PauseButton->Enable(isPlaying);
  p_StopButton->Enable(isPlaying);
  p_RemoveButton->Enable(!selected.empty());
  p_UpButton->Enable(!selected.empty() && selected.front() > 0);
  p_DownButton->Enable(
    !selected.empty() && selected.back() < (int)m_entries.size() - 1);
}

void GOMidiPlaylistPanel::UpdateDockButton() {
  p_DockButton->SetLabel(
    r_host.IsPlaylistDocked() ? _("Open in its own &window")
                              : _("Dock in the &main window"));
  Layout();
}

void GOMidiPlaylistPanel::InsertFiles(const wxArrayString &paths, int pos) {
  std::vector<Entry> newEntries;

  for (const wxString &path : paths) {
    if (is_playlist_file(path)) {
      for (const wxString &listed : read_playlist_file(path))
        newEntries.push_back({listed, m_NextId++});
    } else if (is_midi_file(path))
      newEntries.push_back({path, m_NextId++});
  }
  if (!newEntries.empty()) {
    if (pos < 0 || pos > (int)m_entries.size())
      pos = (int)m_entries.size();
    m_entries.insert(
      m_entries.begin() + pos, newEntries.begin(), newEntries.end());

    std::vector<int> selected;

    for (unsigned newI = 0; newI < newEntries.size(); newI++)
      selected.push_back(pos + (int)newI);
    RefreshList(selected);
    SaveToConfig();
  }
}

void GOMidiPlaylistPanel::DropFiles(
  const wxArrayString &paths, const wxPoint &point) {
  int flags = 0;
  const long item = p_list->HitTest(point, flags);

  InsertFiles(paths, item >= 0 ? (int)item : -1);
}

void GOMidiPlaylistPanel::MoveSelected(int delta) {
  std::vector<int> selected = GetSelectedIndices();
  const int nEntries = (int)m_entries.size();

  if (
    selected.empty() || (delta < 0 && selected.front() == 0)
    || (delta > 0 && selected.back() == nEntries - 1))
    return;
  if (delta < 0)
    for (int &index : selected) {
      std::swap(m_entries[index], m_entries[index - 1]);
      index--;
    }
  else
    for (auto it = selected.rbegin(); it != selected.rend(); ++it) {
      std::swap(m_entries[*it], m_entries[*it + 1]);
      (*it)++;
    }
  RefreshList(selected);
  SaveToConfig();
}

void GOMidiPlaylistPanel::RemoveSelected() {
  const std::vector<int> selected = GetSelectedIndices();

  if (!selected.empty()) {
    for (auto it = selected.rbegin(); it != selected.rend(); ++it)
      m_entries.erase(m_entries.begin() + *it);

    const int next = std::min(selected.front(), (int)m_entries.size() - 1);

    RefreshList(next >= 0 ? std::vector<int>{next} : std::vector<int>{});
    SaveToConfig();
  }
}

bool GOMidiPlaylistPanel::PlayIndex(int index) {
  bool isStarted = false;

  if (!m_IsBusy && index >= 0 && index < (int)m_entries.size()) {
    if (!r_host.GetPlaylistPlayer())
      wxMessageBox(
        _("Load an organ to play the playlist"),
        _("MIDI playlist"),
        wxOK | wxICON_INFORMATION,
        this);
    else {
      const wxString path = m_entries[index].m_path;

      // the loading may show dialogs while the timer is running
      m_IsBusy = true;
      m_CurrentId = m_entries[index].m_id;
      m_IsCurrentStarted = false;
      if (r_host.LoadPlaylistMidiFile(path)) {
        GOMidiPlayer *pPlayer = r_host.GetPlaylistPlayer();

        if (pPlayer && pPlayer->GetFileName() == path) {
          pPlayer->Play();
          isStarted = pPlayer->IsPlaying();
          m_IsCurrentStarted = isStarted;
        }
      }
      m_IsBusy = false;
    }
  }
  UpdateState();
  return isStarted;
}

void GOMidiPlaylistPanel::PlayNeighbour(int delta, bool isAuto) {
  const int nEntries = (int)m_entries.size();

  if (nEntries > 0) {
    const int current = GetCurrentIndex();
    int next = current < 0 ? (delta > 0 ? 0 : nEntries - 1) : current + delta;

    if (next >= nEntries) {
      if (!p_Repeat->GetValue())
        return; // the end of the list
      next = 0;
    } else if (next < 0)
      next = p_Repeat->GetValue() ? nEntries - 1 : 0;
    if (next >= 0 && next < nEntries)
      PlayIndex(next);
  }
}

void GOMidiPlaylistPanel::OnAdd(wxCommandEvent &event) {
  wxFileDialog dlg(
    this,
    _("Add MIDI files to the playlist"),
    r_config.MidiPlayerPath(),
    wxEmptyString,
    _("MIDI files (*.mid;*.midi)|*.mid;*.midi|Playlists (*.m3u;*.m3u8)|*.m3u;"
      "*.m3u8"),
    wxFD_OPEN | wxFD_FILE_MUST_EXIST | wxFD_MULTIPLE);

  if (dlg.ShowModal() == wxID_OK) {
    wxArrayString paths;
    const std::vector<int> selected = GetSelectedIndices();

    dlg.GetPaths(paths);
    // after the last selected row, or at the end
    InsertFiles(paths, selected.empty() ? -1 : selected.back() + 1);
  }
}

void GOMidiPlaylistPanel::OnClear(wxCommandEvent &event) {
  if (
    !m_entries.empty()
    && wxMessageBox(
         _("Remove all files from the playlist?"),
         _("MIDI playlist"),
         wxYES_NO | wxICON_QUESTION,
         this)
      == wxYES) {
    m_entries.clear();
    RefreshList({});
    SaveToConfig();
  }
}

void GOMidiPlaylistPanel::OnOpenList(wxCommandEvent &event) {
  wxFileDialog dlg(
    this,
    _("Open a playlist"),
    r_config.MidiPlayerPath(),
    wxEmptyString,
    _("Playlists (*.m3u;*.m3u8)|*.m3u;*.m3u8"),
    wxFD_OPEN | wxFD_FILE_MUST_EXIST);

  if (dlg.ShowModal() == wxID_OK) {
    const wxArrayString paths = read_playlist_file(dlg.GetPath());

    if (paths.IsEmpty())
      wxMessageBox(
        wxString::Format(_("There are no MIDI files in %s"), dlg.GetPath()),
        _("MIDI playlist"),
        wxOK | wxICON_WARNING,
        this);
    else {
      m_entries.clear();
      InsertFiles(paths);
    }
  }
}

void GOMidiPlaylistPanel::OnSaveList(wxCommandEvent &event) {
  wxFileDialog dlg(
    this,
    _("Save the playlist"),
    r_config.MidiPlayerPath(),
    _("playlist.m3u8"),
    _("Playlists (*.m3u8)|*.m3u8"),
    wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

  if (dlg.ShowModal() == wxID_OK) {
    wxString content = wxT("#EXTM3U\n");

    for (const Entry &entry : m_entries)
      content += entry.m_path + wxT("\n");

    wxFile file;
    const wxScopedCharBuffer utf8 = content.utf8_str();

    if (
      !file.Create(dlg.GetPath(), true)
      || !file.Write(utf8.data(), utf8.length()))
      wxMessageBox(
        wxString::Format(_("Failed to write %s"), dlg.GetPath()),
        _("MIDI playlist"),
        wxOK | wxICON_ERROR,
        this);
  }
}

void GOMidiPlaylistPanel::OnPlay(wxCommandEvent &event) {
  GOMidiPlayer *pPlayer = GetCurrentPlayer();
  const std::vector<int> selected = GetSelectedIndices();
  const int current = GetCurrentIndex();

  if (
    pPlayer && pPlayer->IsPaused()
    && (selected.empty() || selected.front() == current))
    // resume
    pPlayer->Pause();
  else if (!selected.empty())
    PlayIndex(selected.front());
  else if (current >= 0)
    PlayIndex(current);
  else
    PlayIndex(0);
  UpdateState();
}

void GOMidiPlaylistPanel::OnPause(wxCommandEvent &event) {
  GOMidiPlayer *pPlayer = GetCurrentPlayer();

  if (pPlayer)
    pPlayer->Pause();
  UpdateState();
}

void GOMidiPlaylistPanel::OnStop(wxCommandEvent &event) {
  GOMidiPlayer *pPlayer = GetCurrentPlayer();

  m_IsCurrentStarted = false;
  if (pPlayer)
    pPlayer->StopPlaying();
  UpdateState();
}

void GOMidiPlaylistPanel::OnOption(wxCommandEvent &event) {
  r_config.IsMidiPlaylistAutoNext(p_AutoNext->GetValue());
  r_config.IsMidiPlaylistRepeat(p_Repeat->GetValue());
  r_config.Flush();
}

void GOMidiPlaylistPanel::OnActivated(wxListEvent &event) {
  PlayIndex((int)event.GetIndex());
}

void GOMidiPlaylistPanel::OnListKey(wxKeyEvent &event) {
  const int key = event.GetKeyCode();

  if (key == WXK_DELETE || key == WXK_NUMPAD_DELETE)
    RemoveSelected();
  else if (event.AltDown() && (key == WXK_UP || key == WXK_NUMPAD_UP))
    MoveSelected(-1);
  else if (event.AltDown() && (key == WXK_DOWN || key == WXK_NUMPAD_DOWN))
    MoveSelected(+1);
  else
    event.Skip();
}

void GOMidiPlaylistPanel::OnTimer(wxTimerEvent &event) {
  if (m_IsBusy)
    return;

  GOMidiPlayer *pPlayer = GetCurrentPlayer();

  if (pPlayer && pPlayer->IsPlaying())
    // may be started with the button of the organ panel as well
    m_IsCurrentStarted = true;
  else if (m_IsCurrentStarted) {
    // the playing has ended or has been stopped
    const bool isFinished = pPlayer && pPlayer->IsFinished();

    m_IsCurrentStarted = false;
    if (isFinished && p_AutoNext->GetValue()) {
      PlayNeighbour(+1, true);
      return;
    }
  }
  UpdateState();
}
