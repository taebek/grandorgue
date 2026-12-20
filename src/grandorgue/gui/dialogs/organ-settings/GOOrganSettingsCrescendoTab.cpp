/*
 * Copyright 2006 Milan Digital Audio LLC
 * Copyright 2009-2026 GrandOrgue contributors (see AUTHORS)
 * License GPL-2.0 or later
 * (https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).
 */

#include "GOOrganSettingsCrescendoTab.h"

#include <algorithm>
#include <tuple>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/checklst.h>
#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include "combinations/GOSetter.h"
#include "combinations/model/GOCombinationElement.h"
#include "combinations/model/GOGeneralCombination.h"
#include "midi/objects/GOMidiObject.h"
#include "model/GOManual.h"
#include "model/GOOrganModel.h"

#include "GOOrganController.h"

static const wxString WX_TAB_CODE = wxT("Crescendo");
static const wxString WX_TAB_TITLE = _("Crescendo");

enum {
  ID_RELATIVE = 200,
  ID_RELATIVE_STEPS,
  ID_PEDAL_PROGRAM,
  ID_EDIT_PROGRAM,
  ID_ADD_MODE,
  ID_STEP_LIST,
  ID_ELEMENT_LIST,
  ID_COPY_PREV,
  ID_ADD_TO_NEXT,
  ID_CLEAR_STEP,
};

BEGIN_EVENT_TABLE(GOOrganSettingsCrescendoTab, GOOrganSettingsTab)
EVT_CHECKBOX(ID_RELATIVE, GOOrganSettingsCrescendoTab::OnRelativeChanged)
EVT_CHOICE(
  ID_RELATIVE_STEPS, GOOrganSettingsCrescendoTab::OnRelativeStepsChanged)
EVT_CHOICE(ID_PEDAL_PROGRAM, GOOrganSettingsCrescendoTab::OnPedalProgramChanged)
EVT_CHOICE(ID_EDIT_PROGRAM, GOOrganSettingsCrescendoTab::OnEditProgramChanged)
EVT_CHECKBOX(ID_ADD_MODE, GOOrganSettingsCrescendoTab::OnAddModeChanged)
EVT_LISTBOX(ID_STEP_LIST, GOOrganSettingsCrescendoTab::OnStepSelected)
EVT_CHECKLISTBOX(ID_ELEMENT_LIST, GOOrganSettingsCrescendoTab::OnElementToggled)
EVT_BUTTON(ID_COPY_PREV, GOOrganSettingsCrescendoTab::OnCopyPrev)
EVT_BUTTON(ID_ADD_TO_NEXT, GOOrganSettingsCrescendoTab::OnAddToNext)
EVT_BUTTON(ID_CLEAR_STEP, GOOrganSettingsCrescendoTab::OnClearStep)
END_EVENT_TABLE()

static int type_rank(GOCombinationDefinition::ElementType type) {
  switch (type) {
  case GOCombinationDefinition::COMBINATION_SWITCH:
    return 0;
  case GOCombinationDefinition::COMBINATION_STOP:
    return 1;
  case GOCombinationDefinition::COMBINATION_COUPLER:
    return 2;
  case GOCombinationDefinition::COMBINATION_TREMULANT:
    return 3;
  default:
    return 4;
  }
}

static wxString program_name(unsigned program) {
  return wxString::Format(wxT("%c"), wxChar('A' + program));
}

GOOrganSettingsCrescendoTab::GOOrganSettingsCrescendoTab(
  GOOrganModel &organModel, GOOrganSettingsDialogBase *pDlg)
  : GOOrganSettingsTab(pDlg, WX_TAB_CODE, WX_TAB_TITLE) {
  p_controller = dynamic_cast<GOOrganController *>(&organModel);
  p_setter = p_controller ? p_controller->GetSetter() : nullptr;
  m_IsDefaultEnabled = false;
  if (p_setter) {
    m_ProgramCount = GOSetter::GetCrescendoCount();
    m_StepCount = GOSetter::GetCrescendoStepCount();

    GOGeneralCombination *pFirst = p_setter->GetCrescendoStep(0, 0);

    m_ElementCount = pFirst ? pFirst->GetElementDefinitions().size() : 0;
  }

  wxArrayString programs;

  for (unsigned i = 0; i < m_ProgramCount; i++)
    programs.Add(program_name(i));

  wxBoxSizer *const mainSizer = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *const relSizer = new wxBoxSizer(wxHORIZONTAL);

  m_RelativeCheck = new wxCheckBox(
    this,
    ID_RELATIVE,
    _("Centred pedal: up adds stages, down takes them away; any "
      "registration change returns it to the middle"));
  relSizer->Add(m_RelativeCheck, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
  relSizer->Add(
    new wxStaticText(this, wxID_ANY, _("Steps to each side:")),
    0,
    wxALIGN_CENTER_VERTICAL | wxRIGHT,
    5);

  wxArrayString relSteps;

  for (unsigned i = 1; i <= 15; i++)
    relSteps.Add(wxString::Format(wxT("%u"), i));
  m_RelativeStepsChoice = new wxChoice(
    this, ID_RELATIVE_STEPS, wxDefaultPosition, wxDefaultSize, relSteps);
  relSizer->Add(m_RelativeStepsChoice, 0, wxALIGN_CENTER_VERTICAL);
  mainSizer->Add(relSizer, 0, wxALL, 5);

  wxFlexGridSizer *const topSizer = new wxFlexGridSizer(2, 5, 5);

  topSizer->Add(
    new wxStaticText(this, wxID_ANY, _("Program used by the crescendo pedal:")),
    0,
    wxALIGN_CENTER_VERTICAL);
  m_PedalProgramChoice = new wxChoice(
    this, ID_PEDAL_PROGRAM, wxDefaultPosition, wxDefaultSize, programs);
  topSizer->Add(m_PedalProgramChoice, 0, wxALIGN_CENTER_VERTICAL);
  topSizer->Add(
    new wxStaticText(this, wxID_ANY, _("Program to edit:")),
    0,
    wxALIGN_CENTER_VERTICAL);
  m_EditProgramChoice = new wxChoice(
    this, ID_EDIT_PROGRAM, wxDefaultPosition, wxDefaultSize, programs);
  topSizer->Add(m_EditProgramChoice, 0, wxALIGN_CENTER_VERTICAL);
  mainSizer->Add(topSizer, 0, wxALL, 5);

  m_AddModeCheck = new wxCheckBox(
    this,
    ID_ADD_MODE,
    _("Add to the registration drawn by hand (otherwise replace it)"));
  mainSizer->Add(m_AddModeCheck, 0, wxLEFT | wxRIGHT | wxBOTTOM, 5);

  wxBoxSizer *const listsSizer = new wxBoxSizer(wxHORIZONTAL);
  wxBoxSizer *const stepSizer = new wxBoxSizer(wxVERTICAL);

  stepSizer->Add(new wxStaticText(this, wxID_ANY, _("Steps:")), 0, wxBOTTOM, 3);
  m_StepList
    = new wxListBox(this, ID_STEP_LIST, wxDefaultPosition, wxSize(220, 300));
  stepSizer->Add(m_StepList, 1, wxEXPAND);
  listsSizer->Add(stepSizer, 0, wxEXPAND | wxRIGHT, 10);

  wxBoxSizer *const elementSizer = new wxBoxSizer(wxVERTICAL);

  elementSizer->Add(
    new wxStaticText(this, wxID_ANY, _("Sounding at the selected step:")),
    0,
    wxBOTTOM,
    3);
  m_ElementList = new wxCheckListBox(
    this, ID_ELEMENT_LIST, wxDefaultPosition, wxSize(320, 300));
  elementSizer->Add(m_ElementList, 1, wxEXPAND);
  listsSizer->Add(elementSizer, 1, wxEXPAND);
  mainSizer->Add(listsSizer, 1, wxEXPAND | wxALL, 5);

  wxBoxSizer *const buttonSizer = new wxBoxSizer(wxHORIZONTAL);

  m_CopyPrevButton
    = new wxButton(this, ID_COPY_PREV, _("Copy from the previous step"));
  buttonSizer->Add(m_CopyPrevButton, 0, wxRIGHT, 5);
  m_AddToNextButton
    = new wxButton(this, ID_ADD_TO_NEXT, _("Add to all following steps"));
  buttonSizer->Add(m_AddToNextButton, 0, wxRIGHT, 5);
  m_ClearButton = new wxButton(this, ID_CLEAR_STEP, _("Clear the step"));
  buttonSizer->Add(m_ClearButton, 0);
  mainSizer->Add(buttonSizer, 0, wxALL, 5);

  mainSizer->Add(
    new wxStaticText(
      this,
      wxID_ANY,
      _("Step 1 is the closed pedal. Moving the pedal back switches off what "
        "the following steps have switched on.")),
    0,
    wxALL,
    5);

  SetSizer(mainSizer);

  FillElementList();
  if (!p_setter) {
    m_RelativeCheck->Disable();
    m_RelativeStepsChoice->Disable();
    m_PedalProgramChoice->Disable();
    m_EditProgramChoice->Disable();
    m_AddModeCheck->Disable();
    m_StepList->Disable();
    m_ElementList->Disable();
  }
}

void GOOrganSettingsCrescendoTab::FillElementList() {
  m_ElementList->Clear();
  m_ShownElements.clear();
  if (!p_setter || !m_ElementCount)
    return;

  GOOrganModel &organModel = *p_controller;
  const auto &elements
    = p_setter->GetCrescendoStep(0, 0)->GetElementDefinitions();
  wxArrayString labels;
  std::vector<std::tuple<int, unsigned, wxString>> shown;

  for (unsigned i = 0; i < elements.size(); i++) {
    const auto &e = elements[i];

    // elements switched by other elements only (e.g. noises) are not shown
    if (!e.control || !e.control->IsControlledByUser())
      continue;
    // nor the virtual couplers added by GrandOrgue
    if (
      e.type == GOCombinationDefinition::COMBINATION_COUPLER && e.manual >= 0) {
      GOManual *pManual = organModel.GetManual(e.manual);

      if (pManual && e.index > pManual->GetODFCouplerCount())
        continue;
    }

    const GOMidiObject *pObj = dynamic_cast<const GOMidiObject *>(e.control);
    wxString name = pObj ? pObj->GetName() : wxString();

    if (name.IsEmpty())
      name = wxString::Format(
        wxT("%s %u"),
        GOCombinationDefinition::ELEMENT_TYPE_NAMES[e.type],
        e.index);
    if (e.type == GOCombinationDefinition::COMBINATION_TREMULANT)
      name = wxString::Format(_("%s (tremulant)"), name);
    else if (e.type == GOCombinationDefinition::COMBINATION_COUPLER)
      name = wxString::Format(_("%s (coupler)"), name);
    if (e.manual >= 0) {
      GOManual *pManual = organModel.GetManual(e.manual);

      if (pManual)
        name = pManual->GetName() + wxT(": ") + name;
    }
    shown.push_back({type_rank(e.type), i, name});
  }
  // switches and stops first, then couplers and tremulants
  std::stable_sort(
    shown.begin(), shown.end(), [](const auto &a, const auto &b) {
      return std::get<0>(a) < std::get<0>(b);
    });
  for (const auto &s : shown) {
    m_ShownElements.push_back(std::get<1>(s));
    labels.Add(std::get<2>(s));
  }
  m_ElementList->Append(labels);
}

void GOOrganSettingsCrescendoTab::LoadFromSetter() {
  if (!p_setter)
    return;
  m_Steps.assign(
    m_ProgramCount,
    std::vector<std::vector<bool>>(
      m_StepCount, std::vector<bool>(m_ElementCount, false)));
  m_IsOverride.assign(m_ProgramCount, false);
  for (unsigned p = 0; p < m_ProgramCount; p++) {
    m_IsOverride[p] = p_setter->IsCrescendoOverrideMode(p);
    for (unsigned s = 0; s < m_StepCount; s++) {
      GOGeneralCombination *pCmb = p_setter->GetCrescendoStep(p, s);

      for (unsigned i = 0; i < m_ElementCount; i++)
        m_Steps[p][s][i] = pCmb->GetElementState(i) == BOOL3_TRUE;
    }
  }
  m_IsRelative = p_setter->IsCrescendoRelative();
  m_RelativeSteps = p_setter->GetCrescendoRelativeSteps();
  m_RelativeCheck->SetValue(m_IsRelative);
  m_RelativeStepsChoice->SetSelection(std::clamp(m_RelativeSteps, 1u, 15u) - 1);
  m_RelativeStepsChoice->Enable(m_IsRelative);
  m_PedalProgram = p_setter->GetSelectedCrescendo();
  m_CurrProgram = m_PedalProgram;
  m_PedalProgramChoice->SetSelection(m_PedalProgram);
  m_EditProgramChoice->SetSelection(m_CurrProgram);
  ShowProgram();
  SetModified(false);
}

bool GOOrganSettingsCrescendoTab::TransferDataToWindow() {
  LoadFromSetter();
  NotifyButtonStatesChanged();
  return true;
}

wxString GOOrganSettingsCrescendoTab::StepLabel(unsigned step) const {
  unsigned count = 0;

  for (bool isOn : m_Steps[m_CurrProgram][step])
    count += isOn;

  wxString label = wxString::Format(_("Step %u"), step + 1);

  if (step == 0)
    label += _(" (pedal closed)");
  if (count)
    label += wxString::Format(_(": %u sounding"), count);
  return label;
}

void GOOrganSettingsCrescendoTab::UpdateStepLabel(unsigned step) {
  m_StepList->SetString(step, StepLabel(step));
}

void GOOrganSettingsCrescendoTab::ShowProgram() {
  if (m_Steps.empty())
    return;
  m_AddModeCheck->SetValue(!m_IsOverride[m_CurrProgram]);

  wxArrayString labels;

  for (unsigned s = 0; s < m_StepCount; s++)
    labels.Add(StepLabel(s));
  m_StepList->Set(labels);
  if (m_CurrStep >= m_StepCount)
    m_CurrStep = 0;
  m_StepList->SetSelection(m_CurrStep);
  ShowStep();
}

void GOOrganSettingsCrescendoTab::ShowStep() {
  const std::vector<bool> &step = m_Steps[m_CurrProgram][m_CurrStep];

  for (unsigned l = 0; l < m_ShownElements.size(); l++)
    m_ElementList->Check(l, step[m_ShownElements[l]]);
  UpdateButtons();
}

void GOOrganSettingsCrescendoTab::UpdateButtons() {
  m_CopyPrevButton->Enable(p_setter && m_CurrStep > 0);
  m_AddToNextButton->Enable(p_setter && m_CurrStep + 1 < m_StepCount);
  m_ClearButton->Enable(p_setter != nullptr);
}

void GOOrganSettingsCrescendoTab::OnRelativeChanged(wxCommandEvent &e) {
  m_IsRelative = m_RelativeCheck->GetValue();
  m_RelativeStepsChoice->Enable(m_IsRelative);
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::OnRelativeStepsChanged(wxCommandEvent &e) {
  m_RelativeSteps = m_RelativeStepsChoice->GetSelection() + 1;
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::OnPedalProgramChanged(wxCommandEvent &e) {
  m_PedalProgram = m_PedalProgramChoice->GetSelection();
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::OnEditProgramChanged(wxCommandEvent &e) {
  m_CurrProgram = m_EditProgramChoice->GetSelection();
  ShowProgram();
}

void GOOrganSettingsCrescendoTab::OnAddModeChanged(wxCommandEvent &e) {
  m_IsOverride[m_CurrProgram] = !m_AddModeCheck->GetValue();
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::OnStepSelected(wxCommandEvent &e) {
  int sel = m_StepList->GetSelection();

  if (sel >= 0) {
    m_CurrStep = sel;
    ShowStep();
  }
}

void GOOrganSettingsCrescendoTab::OnElementToggled(wxCommandEvent &e) {
  unsigned l = e.GetInt();

  if (l < m_ShownElements.size()) {
    m_Steps[m_CurrProgram][m_CurrStep][m_ShownElements[l]]
      = m_ElementList->IsChecked(l);
    UpdateStepLabel(m_CurrStep);
    NotifyModified();
  }
}

void GOOrganSettingsCrescendoTab::OnCopyPrev(wxCommandEvent &e) {
  if (m_CurrStep > 0) {
    m_Steps[m_CurrProgram][m_CurrStep] = m_Steps[m_CurrProgram][m_CurrStep - 1];
    UpdateStepLabel(m_CurrStep);
    ShowStep();
    NotifyModified();
  }
}

void GOOrganSettingsCrescendoTab::OnAddToNext(wxCommandEvent &e) {
  auto &program = m_Steps[m_CurrProgram];

  for (unsigned s = m_CurrStep + 1; s < m_StepCount; s++) {
    for (unsigned i = 0; i < m_ElementCount; i++)
      if (program[m_CurrStep][i])
        program[s][i] = true;
    UpdateStepLabel(s);
  }
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::OnClearStep(wxCommandEvent &e) {
  m_Steps[m_CurrProgram][m_CurrStep].assign(m_ElementCount, false);
  UpdateStepLabel(m_CurrStep);
  ShowStep();
  NotifyModified();
}

void GOOrganSettingsCrescendoTab::DiscardChanges() {
  unsigned step = m_CurrStep;

  LoadFromSetter();
  m_CurrStep = step;
  m_StepList->SetSelection(m_CurrStep);
  ShowStep();
  NotifyButtonStatesChanged();
}

void GOOrganSettingsCrescendoTab::ApplyChanges() {
  if (!p_setter)
    return;
  for (unsigned p = 0; p < m_ProgramCount; p++) {
    // an element sounding at any step is switched off explicitly at the
    // other steps, so moving the pedal back releases it
    std::vector<bool> isUsed(m_ElementCount, false);

    for (unsigned s = 0; s < m_StepCount; s++)
      for (unsigned i = 0; i < m_ElementCount; i++)
        if (m_Steps[p][s][i])
          isUsed[i] = true;
    for (unsigned s = 0; s < m_StepCount; s++) {
      GOGeneralCombination *pCmb = p_setter->GetCrescendoStep(p, s);

      for (unsigned i = 0; i < m_ElementCount; i++)
        pCmb->SetElementState(
          i,
          m_Steps[p][s][i] ? BOOL3_TRUE
            : isUsed[i]    ? BOOL3_FALSE
                           : BOOL3_DEFAULT);
    }
    p_setter->SetCrescendoOverrideMode(p, m_IsOverride[p]);
  }
  p_setter->SelectCrescendo(m_PedalProgram);
  if (m_IsRelative)
    p_setter->SetCrescendoRelative(true, m_RelativeSteps);
  else {
    p_setter->SetCrescendoRelative(false, m_RelativeSteps);
    p_setter->ReapplyCrescendo();
  }
  p_controller->SetOrganModified();
  NotifyModified(false);
}
