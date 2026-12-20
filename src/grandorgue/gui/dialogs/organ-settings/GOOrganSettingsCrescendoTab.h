/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#ifndef GOORGANSETTINGSCRESCENDOTAB_H
#define GOORGANSETTINGSCRESCENDOTAB_H

#include <vector>

#include <wx/event.h>

#include "GOOrganSettingsTab.h"

class wxButton;
class wxCheckBox;
class wxCheckListBox;
class wxChoice;
class wxListBox;

class GOOrganController;
class GOOrganModel;
class GOSetter;

/**
 * The tab of the organ settings dialog for customizing the crescendo pedal:
 * which program (A-D) the pedal uses, whether a program adds to the
 * registration or replaces it, and which stops, couplers, tremulants and
 * switches sound at each step of a program.
 */
class GOOrganSettingsCrescendoTab : public GOOrganSettingsTab {
private:
  GOOrganController *p_controller;
  GOSetter *p_setter;
  unsigned m_ElementCount = 0;
  unsigned m_StepCount = 0;
  unsigned m_ProgramCount = 0;
  // element indices shown in m_ElementList, in the list order
  std::vector<unsigned> m_ShownElements;

  // edited copy: [program][step][element] = sounding
  std::vector<std::vector<std::vector<bool>>> m_Steps;
  std::vector<bool> m_IsOverride;
  unsigned m_PedalProgram = 0;
  bool m_IsRelative = true;
  unsigned m_RelativeSteps = 10;
  // which program and step are shown now
  unsigned m_CurrProgram = 0;
  unsigned m_CurrStep = 0;

  wxCheckBox *m_RelativeCheck;
  wxChoice *m_RelativeStepsChoice;
  wxChoice *m_PedalProgramChoice;
  wxChoice *m_EditProgramChoice;
  wxCheckBox *m_AddModeCheck;
  wxListBox *m_StepList;
  wxCheckListBox *m_ElementList;
  wxButton *m_CopyPrevButton;
  wxButton *m_AddToNextButton;
  wxButton *m_ClearButton;

public:
  GOOrganSettingsCrescendoTab(
    GOOrganModel &organModel, GOOrganSettingsDialogBase *pDlg);

private:
  void LoadFromSetter();
  void FillElementList();
  void ShowProgram();
  void ShowStep();
  wxString StepLabel(unsigned step) const;
  void UpdateStepLabel(unsigned step);
  void UpdateButtons();

  bool TransferDataToWindow() override;

  void OnRelativeChanged(wxCommandEvent &e);
  void OnRelativeStepsChanged(wxCommandEvent &e);
  void OnPedalProgramChanged(wxCommandEvent &e);
  void OnEditProgramChanged(wxCommandEvent &e);
  void OnAddModeChanged(wxCommandEvent &e);
  void OnStepSelected(wxCommandEvent &e);
  void OnElementToggled(wxCommandEvent &e);
  void OnCopyPrev(wxCommandEvent &e);
  void OnAddToNext(wxCommandEvent &e);
  void OnClearStep(wxCommandEvent &e);

public:
  void ResetToDefault() override {}
  void DiscardChanges() override;
  void ApplyChanges() override;

  DECLARE_EVENT_TABLE()
};

#endif /* GOORGANSETTINGSCRESCENDOTAB_H */
