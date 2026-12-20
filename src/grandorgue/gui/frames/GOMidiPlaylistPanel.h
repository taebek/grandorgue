/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOMIDIPLAYLISTPANEL_H
#define GOMIDIPLAYLISTPANEL_H

#include <vector>

#include <wx/panel.h>
#include <wx/timer.h>

class GOConfig;
class GOMidiPlayer;
class wxButton;
class wxCheckBox;
class wxListEvent;
class wxListView;
class wxStaticText;

/** What the MIDI playlist needs from the window that contains it */
class GOMidiPlaylistHost {
public:
  virtual ~GOMidiPlaylistHost() = default;

  /** @return the MIDI player of the loaded organ, or nullptr */
  virtual GOMidiPlayer *GetPlaylistPlayer() const = 0;
  /**
   * Loads the MIDI file into the MIDI player of the loaded organ. May ask the
   * user for the MIDI channel mapping
   * @return whether the file has been loaded
   */
  virtual bool LoadPlaylistMidiFile(const wxString &path) = 0;
  /** @return whether the playlist is a tab of the main window */
  virtual bool IsPlaylistDocked() const = 0;
  /** Moves the playlist between a tab of the main window and its own window */
  virtual void TogglePlaylistDocking() = 0;
};

/**
 * A list of MIDI files that may be played one after the other by the MIDI
 * player of the loaded organ. The files may be added, removed and reordered.
 * The list is stored in the settings.
 */
class GOMidiPlaylistPanel : public wxPanel {
private:
  struct Entry {
    wxString m_path;
    // identifies the entry even if the list is reordered
    unsigned m_id;
  };

  GOConfig &r_config;
  GOMidiPlaylistHost &r_host;
  std::vector<Entry> m_entries;
  unsigned m_NextId;
  // the entry being played or the last played one, 0 if none
  unsigned m_CurrentId;
  // whether the MIDI player has been seen playing the current entry
  bool m_IsCurrentStarted;
  // whether a file is being loaded (dialogs may be shown meanwhile)
  bool m_IsBusy;
  // the texts and the states last shown, to avoid flickering
  wxString m_StatusText;
  int m_ShownCurrentIndex;
  bool m_ShownIsPaused;

  wxListView *p_list;
  wxButton *p_PlayButton;
  wxButton *p_PauseButton;
  wxButton *p_StopButton;
  wxButton *p_PrevButton;
  wxButton *p_NextButton;
  wxButton *p_RemoveButton;
  wxButton *p_UpButton;
  wxButton *p_DownButton;
  wxButton *p_DockButton;
  wxCheckBox *p_AutoNext;
  wxCheckBox *p_Repeat;
  wxStaticText *p_status;
  wxTimer m_timer;

  /** @return the index of the entry with the id, or -1 */
  int FindIndex(unsigned id) const;
  /** @return the indices of the selected rows, ascending */
  std::vector<int> GetSelectedIndices() const;
  /** @return the index of the current entry, or -1 */
  int GetCurrentIndex() const { return FindIndex(m_CurrentId); }
  /** @return the player if it has loaded the file of the current entry */
  GOMidiPlayer *GetCurrentPlayer() const;

  /** Writes the list to the settings */
  void SaveToConfig();
  /** Fills the list from the settings */
  void LoadFromConfig();
  /** Fills the list control from m_entries and selects some rows */
  void RefreshList(const std::vector<int> &selected);
  /** Shows the playing marker, the status and the button states */
  void UpdateState();

  /**
   * Inserts files to the list
   * @param paths the files to add
   * @param pos the index to insert at, -1 means the end
   */
  void InsertFiles(const wxArrayString &paths, int pos = -1);
  /**
   * Moves the selected entries one row up or down
   * @param delta -1 for up, +1 for down
   */
  void MoveSelected(int delta);
  void RemoveSelected();

  /**
   * Loads and starts playing an entry
   * @return whether the playing has started
   */
  bool PlayIndex(int index);
  /**
   * Plays the entry after or before the current one
   * @param delta +1 for the next, -1 for the previous
   * @param isAuto whether the current entry has just ended (stops after the
   *   last one if repeat is off)
   */
  void PlayNeighbour(int delta, bool isAuto);

  void OnAdd(wxCommandEvent &event);
  void OnRemove(wxCommandEvent &event) { RemoveSelected(); }
  void OnUp(wxCommandEvent &event) { MoveSelected(-1); }
  void OnDown(wxCommandEvent &event) { MoveSelected(+1); }
  void OnClear(wxCommandEvent &event);
  void OnOpenList(wxCommandEvent &event);
  void OnSaveList(wxCommandEvent &event);
  void OnPlay(wxCommandEvent &event);
  void OnPause(wxCommandEvent &event);
  void OnStop(wxCommandEvent &event);
  void OnPrev(wxCommandEvent &event) { PlayNeighbour(-1, false); }
  void OnNext(wxCommandEvent &event) { PlayNeighbour(+1, false); }
  void OnDock(wxCommandEvent &event) { r_host.TogglePlaylistDocking(); }
  void OnOption(wxCommandEvent &event);
  void OnActivated(wxListEvent &event);
  void OnSelectionChanged(wxListEvent &event) { UpdateState(); }
  void OnListKey(wxKeyEvent &event);
  void OnTimer(wxTimerEvent &event);

public:
  GOMidiPlaylistPanel(
    wxWindow *parent, GOConfig &config, GOMidiPlaylistHost &host);
  ~GOMidiPlaylistPanel();

  /** Adds files dropped onto the list */
  void DropFiles(const wxArrayString &paths, const wxPoint &point);
  /** Shows the label of the docking button according to the docking state */
  void UpdateDockButton();
};

#endif
