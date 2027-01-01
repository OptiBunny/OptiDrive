// launcher.h -- game files and a tabbed editor for all game settings.
#pragma once

#include <wx/frame.h>

#include <utility>
#include <vector>

#include "keys.h"

class wxButton;
class wxCheckBox;
class wxChoice;
class wxNotebook;
class wxPanel;
class wxRadioButton;
class wxSimplebook;
class wxScrolledWindow;
class wxSizer;
class wxSpinCtrl;
class wxStaticBitmap;
class wxStaticText;
class wxTextCtrl;

extern const char* const APP_TITLE;

// The values of the check boxes, radio buttons, choices and spin controls on a page, to put back on Cancel.
class PageValues {
public:
    void Take(wxWindow* page);
    // Puts the values back without events; the caller updates what depends on them.
    void Restore() const;
    void Clear() { values_.clear(); }

private:
    std::vector<std::pair<wxWindow*, int>> values_;
};

// Game settings > Graphics.
struct Look {
    int resScale = 4;        // --res-scale
    bool spriteMax = true;   // --sprite-detail max / auto
    int frameRate = 60;      // --frame-rate
    int crt = 0;             // CRT_PRESETS selection, 0 = off
};

class LauncherFrame : public wxFrame {
public:
    LauncherFrame();

private:
    wxWindow* CreateMainPage(wxWindow* parent);
    wxWindow* CreateVersionPage(wxWindow* parent);
    wxWindow* CreateSettingsPage(wxWindow* parent);
    wxWindow* CreateGraphicsPage(wxWindow* parent);
    wxWindow* CreateControlsPage(wxWindow* parent);
    void CreateMenus();
#ifdef __WXMSW__
    WXLRESULT MSWWindowProc(WXUINT msg, WXWPARAM wParam, WXLPARAM lParam) override;
#endif

    bool AmigaChosen() const;
    bool NeedsAmigaDisk() const;
    // Rules can also require the Amiga disk when playing the PC version.
    void ShowVersion();
    // Checks the folders and the program and enables Play to match.
    void UpdateState();
    // The master checkbox reflects all eleven saved choices.
    void UpdateAllBox();
    void Browse(wxTextCtrl* text, bool folder, const wxString& title);
    void Play();
    void About();
    void Preferences();
    void SetTopmost(bool on);
    void Save();
    void FlushSettings();

    // The first tab opened starts one edit session for all tabs.
    void OpenPage(int page);
    void ResetGameSettings();
    void ResetGraphics();
    void ResetKeys();
    void ApplyPage();
    void CancelPage();
    void ClosePage();
    void FitPage();
    void ShowLook(const Look& look);
    Look EditedLook() const;
    void ChangeKey(int action);
    void ShowEditedKeys();

    wxSimplebook* book_ = nullptr;
    wxNotebook* settings_ = nullptr;
    wxScrolledWindow* viewport_ = nullptr;
    wxStaticText* rulesNote_ = nullptr;
    wxStaticText* featureStatus_ = nullptr;
    wxButton* apply_ = nullptr;
    wxButton* settingsButton_ = nullptr;
    wxRadioButton* pc_ = nullptr;
    wxRadioButton* amigaVersion_ = nullptr;
    wxChoice* rules_ = nullptr;
    wxTextCtrl* folder_ = nullptr;
    wxStaticText* diskLabel_ = nullptr;
    wxTextCtrl* disk_ = nullptr;
    wxButton* diskBrowse_ = nullptr;
    wxTextCtrl* program_ = nullptr;
    wxStaticBitmap* statusIcon_ = nullptr;
    wxStaticText* statusNote_ = nullptr;
    wxCheckBox* biosKeys_ = nullptr;
    wxCheckBox* mouse_ = nullptr;
    wxCheckBox* allAmiga_ = nullptr;
    // Keep the command-line order even when the controls are grouped differently.
    std::vector<wxCheckBox*> features_;
    wxButton* play_ = nullptr;

    // Snapshot taken once, before the first settings tab opens.
    PageValues opened_;

    // The Graphics page.
    wxChoice* scale_ = nullptr;
    wxCheckBox* fullscreen_ = nullptr;
    wxChoice* resolution_ = nullptr;
    wxChoice* detail_ = nullptr;
    wxSpinCtrl* frameRate_ = nullptr;
    wxChoice* crt_ = nullptr;
    Look look_;  // saved

    // The Controls tab: one button per action.
    std::vector<wxButton*> keyButtons_;
    keys::Bindings bindings_;  // saved
    keys::Bindings edited_;    // on the Controls tab

    bool topmost_ = false;
    bool saveWarningShown_ = false;
    bool loading_ = true;
};
