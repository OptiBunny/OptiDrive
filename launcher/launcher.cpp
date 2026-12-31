// launcher.cpp -- the launcher window.
#include "launcher.h"

#include <wx/artprov.h>
#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/dialog.h>
#include <wx/dirdlg.h>
#include <wx/display.h>
#include <wx/filedlg.h>
#include <wx/filename.h>
#include <wx/hyperlink.h>
#include <wx/menu.h>
#include <wx/msgdlg.h>
#include <wx/notebook.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/radiobut.h>
#include <wx/simplebook.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbmp.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#ifdef __WXMSW__
#include <wx/msw/wrapcctl.h>
#include <shellapi.h>
#endif

#include "game.h"
#include "icon.h"
#include "settings.h"
#include "version.h"

const char* const APP_TITLE = "Test Drive Enhanced";

namespace {

const char* const WEBSITE = "https://kkania.com";
const char* const SOURCE = "https://github.com/kylofon/testdrive-enhanced";
const char* const SUPPORT = "https://buymeacoffee.com/krzysztofkania";
const char* const OPTIDRIVE_SOURCE = "https://github.com/OptiBunny/OptiDrive";
const char* const SECTION = "Game";

enum { ID_VERSION = wxID_HIGHEST + 1, ID_GRAPHICS, ID_CONTROLS, ID_ABOUT };
enum Page { PAGE_MAIN, PAGE_SETTINGS };
enum Tab { TAB_VERSION, TAB_GRAPHICS, TAB_CONTROLS };
enum Rule { DOS_RULE, AMIGA_RULE };

const int PAGE_WIDTH = 520, SETTINGS_WIDTH = 680;
// The outer margin, the space between boxes and rows, and between a label and its control (DIP).
const int MARGIN = 12, GAP = 8, SMALL = 4;

const int MIN_SCALE = 1, MAX_SCALE = 6, DEFAULT_SCALE = 3;
const int MIN_RES = 1, MAX_RES = 8;
const int MAX_FRAME_RATE = 240;

#ifdef TDE_CRT
constexpr bool CRT_AVAILABLE = true;
#else
constexpr bool CRT_AVAILABLE = false;
#endif

// Keep stable names in settings.ini and on the command line, independent of the labels.
constexpr struct CrtPreset {
    const char* name;
    const wchar_t* label;
} CRT_PRESETS[] = {
    {"off", L"Off"},
    {"high-clean", L"High Res – Clean"},
    {"high-dirty", L"High Res – Dirty"},
    {"low-clean", L"Low Res – Clean"},
    {"low-dirty", L"Low Res – Dirty"},
};
constexpr int CRT_COUNT = static_cast<int>(sizeof CRT_PRESETS / sizeof CRT_PRESETS[0]);

#ifdef __WXMSW__
HRESULT CALLBACK AboutCallback(HWND hwnd, UINT msg, WPARAM, LPARAM lp, LONG_PTR) {
    if (msg == TDN_HYPERLINK_CLICKED)
        ShellExecuteW(hwnd, L"open", reinterpret_cast<LPCWSTR>(lp), nullptr, nullptr, SW_SHOWNORMAL);
    return S_OK;
}
#else
// A label and a link on one line, for the portable About box.
void AddLink(wxWindow* parent, wxSizer* sizer, const wxString& label, const wxString& text, const wxString& url) {
    auto* line = new wxBoxSizer(wxHORIZONTAL);
    line->Add(new wxStaticText(parent, wxID_ANY, label + " "), 0, wxALIGN_CENTER_VERTICAL);
    line->Add(new wxHyperlinkCtrl(parent, wxID_ANY, text, url), 0, wxALIGN_CENTER_VERTICAL);
    sizer->Add(line);
}
#endif

// Sets the status line under the Game files box's rows, wrapped to the width it has beside its icon on the main
// page, so a long line doesn't widen the window.
void SetStatus(wxStaticText* text, wxStaticBitmap* icon, const wxString& label) {
    auto* box = static_cast<wxStaticBox*>(text->GetParent());
    int top = 0, other = 0;
    box->GetBordersForSizer(&top, &other);
    text->SetLabel(label);
    text->Wrap(box->FromDIP(PAGE_WIDTH - 2 * MARGIN - 2 * GAP - SMALL) - 2 * other - icon->GetBestSize().x);
}

// A label, a text field and a Browse button in a row of a two-column grid.
wxTextCtrl* PathRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& label, const wxString& tip,
                    wxStaticText** labelOut, wxButton** browse) {
    auto* text = new wxStaticText(parent, wxID_ANY, label);
    grid->Add(text, 0, wxALIGN_CENTER_VERTICAL);
    if (labelOut) *labelOut = text;
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    auto* field = new wxTextCtrl(parent, wxID_ANY, wxEmptyString);  // fills the row
    field->SetToolTip(tip);
    *browse = new wxButton(parent, wxID_ANY, wxString::FromUTF8("B&rowse…"));
    row->Add(field, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, parent->FromDIP(GAP));
    row->Add(*browse, 0, wxALIGN_CENTER_VERTICAL);
    grid->Add(row, 1, wxEXPAND);
    return field;
}

// A label and a choice in a row of a two-column grid.
wxChoice* ChoiceRow(wxWindow* parent, wxFlexGridSizer* grid, const wxString& label, const wxString& tip) {
    grid->Add(new wxStaticText(parent, wxID_ANY, label), 0, wxALIGN_CENTER_VERTICAL);
    auto* choice = new wxChoice(parent, wxID_ANY);
    choice->SetToolTip(tip);
    grid->Add(choice, 0, wxALIGN_CENTER_VERTICAL);
    return choice;
}

Look LoadLook() {
    Look look;
    look.resScale = wxMax(MIN_RES, wxMin(MAX_RES, settings::GetInt(SECTION, "Resolution", look.resScale)));
    look.spriteMax = settings::GetInt(SECTION, "SpriteDetailMax", 1) != 0;
    look.frameRate = wxMax(0, wxMin(MAX_FRAME_RATE, settings::GetInt(SECTION, "FrameRate", look.frameRate)));
    if (CRT_AVAILABLE) {
        const wxString name = settings::GetString(SECTION, "CrtShader", "off");
        for (int i = 1; i < CRT_COUNT; ++i)
            if (name == CRT_PRESETS[i].name) look.crt = i;
    }
    return look;
}

void SaveLook(const Look& look) {
    settings::SetInt(SECTION, "Resolution", look.resScale);
    settings::SetInt(SECTION, "SpriteDetailMax", look.spriteMax ? 1 : 0);
    settings::SetInt(SECTION, "FrameRate", look.frameRate);
    // Keep an existing preference intact if this build cannot use it.
    if (CRT_AVAILABLE) settings::SetString(SECTION, "CrtShader", CRT_PRESETS[look.crt].name);
}

wxString LoadPath(const char* key, const wxString& def) {
    const wxString value = settings::GetString(SECTION, key, "");
    return value.empty() ? def : settings::ResolvePath(value);
}

void SavePath(const char* key, const wxString& path, const wxString& def) {
    settings::SetString(SECTION, key, settings::StoredPath(path, def));
}

}  // namespace

void PageValues::Take(wxWindow* page) {
    for (wxWindow* child : page->GetChildren()) {
        if (auto* check = wxDynamicCast(child, wxCheckBox))
            values_.emplace_back(child, check->Get3StateValue());
        else if (auto* radio = wxDynamicCast(child, wxRadioButton))
            values_.emplace_back(child, radio->GetValue() ? 1 : 0);
        else if (auto* choice = wxDynamicCast(child, wxChoice))
            values_.emplace_back(child, choice->GetSelection());
        else if (auto* spin = wxDynamicCast(child, wxSpinCtrl))
            values_.emplace_back(child, spin->GetValue());
        else
            Take(child);  // the controls in a group box
    }
}

void PageValues::Restore() const {
    for (const auto& [window, value] : values_) {
        if (auto* check = wxDynamicCast(window, wxCheckBox)) {
            if (check->Is3State()) check->Set3StateValue(static_cast<wxCheckBoxState>(value));
            else check->SetValue(value != wxCHK_UNCHECKED);
        } else if (auto* radio = wxDynamicCast(window, wxRadioButton)) {
            if (value) radio->SetValue(true);
        } else if (auto* choice = wxDynamicCast(window, wxChoice)) {
            choice->SetSelection(value);
        } else if (auto* spin = wxDynamicCast(window, wxSpinCtrl)) {
            spin->SetValue(value);
        }
    }
}

LauncherFrame::LauncherFrame()
    : wxFrame(nullptr, wxID_ANY, APP_TITLE, wxDefaultPosition, wxDefaultSize,
              wxDEFAULT_FRAME_STYLE & ~(wxRESIZE_BORDER | wxMAXIMIZE_BOX)) {
    SetIcons(AppIcons());
    topmost_ = settings::GetInt("Preferences", "AlwaysOnTop", 0) != 0;
    if (topmost_) SetWindowStyleFlag(GetWindowStyleFlag() | wxSTAY_ON_TOP);
    bindings_ = keys::Load();
    edited_ = bindings_;
    look_ = LoadLook();

    features_.assign(AMIGA_FEATURE_COUNT, nullptr);
    book_ = new wxSimplebook(this);
    book_->AddPage(CreateMainPage(book_), "Game");
    book_->AddPage(CreateSettingsPage(book_), "Game settings");
    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(book_, 1, wxEXPAND);
    SetSizer(all);
    CreateMenus();

    // Settings from the last run.
    folder_->ChangeValue(LoadPath("GameFolder", DefaultGameDir()));
    disk_->ChangeValue(LoadPath("AmigaDisk", DefaultAmigaDisk()));
    program_->ChangeValue(LoadPath("Program", DefaultProgram()));
    (settings::GetString(SECTION, "Version", "pc") == "amiga" ? amigaVersion_ : pc_)->SetValue(true);
    const int rules = settings::GetInt(SECTION, "Rules", -1);
    rules_->SetSelection(rules == DOS_RULE || rules == AMIGA_RULE ? rules : (AmigaChosen() ? AMIGA_RULE : DOS_RULE));
    scale_->SetSelection(
        wxMax(MIN_SCALE, wxMin(MAX_SCALE, settings::GetInt(SECTION, "Scale", DEFAULT_SCALE))) - MIN_SCALE);
    fullscreen_->SetValue(settings::GetInt(SECTION, "Fullscreen", 0) != 0);
    biosKeys_->SetValue(settings::GetInt(SECTION, "BiosKeys", 0) != 0);
    mouse_->SetValue(settings::GetInt(SECTION, "Mouse", 0) != 0);
    for (int i = 0; i < AMIGA_FEATURE_COUNT; ++i)
        features_[i]->SetValue(settings::GetInt(SECTION, AMIGA_FEATURES[i].setting, 1) != 0);
    ShowLook(look_);
    ShowEditedKeys();
    loading_ = false;
    ShowVersion();

    Bind(wxEVT_ACTIVATE, [this](wxActivateEvent& event) {
        if (event.GetActive()) UpdateState();  // files may have been copied in meanwhile
        event.Skip();
    });
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
        if (book_->GetSelection() != PAGE_SETTINGS) {
            event.Skip();
            return;
        }
        if (event.GetKeyCode() == WXK_ESCAPE) {
            CancelPage();
        } else if (event.GetKeyCode() == WXK_TAB && event.ControlDown() && !event.AltDown()) {
            // Also handle the shortcut when focus is on Apply or Cancel outside the notebook.
            settings_->AdvanceSelection(!event.ShiftDown());
            settings_->SetFocus();
        } else {
            event.Skip();
        }
    });
    Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent&) {
        if (book_->GetSelection() == PAGE_SETTINGS) CancelPage();
        Save();
        Destroy();
    });

    FitPage();
    if (!settings::RestoreWindowPosition(SECTION, this)) Centre();
}

wxWindow* LauncherFrame::CreateMainPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(MARGIN), gap = FromDIP(GAP), small = FromDIP(SMALL);

    // Either the version or the rules can make the Amiga disk relevant.
    auto* filesBox = new wxStaticBoxSizer(wxVERTICAL, page, "Game files");
    wxWindow* fb = filesBox->GetStaticBox();
    auto* filesGrid = new wxFlexGridSizer(2, gap, small);
    filesGrid->AddGrowableCol(1);
    wxButton* browseFolder = nullptr;
    wxButton* browseProgram = nullptr;
    folder_ = PathRow(fb, filesGrid, "&Folder:", "The folder with the DOS game's files (TDEGA.EXE and the rest).",
                      nullptr, &browseFolder);
    disk_ = PathRow(fb, filesGrid, "Amiga &disk:",
                    "The Amiga disk image (.adf), a folder holding it, or a folder with the files of the disk.",
                    &diskLabel_, &diskBrowse_);
    program_ = PathRow(fb, filesGrid, "Pro&gram:", "testdrive-enhanced, the game.", nullptr, &browseProgram);
    auto* statusRow = new wxBoxSizer(wxHORIZONTAL);
    statusIcon_ = new wxStaticBitmap(fb, wxID_ANY, wxArtProvider::GetBitmapBundle(wxART_WARNING, wxART_MENU));
    statusNote_ = new wxStaticText(fb, wxID_ANY, wxEmptyString);
    statusRow->Add(statusIcon_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, small);
    statusRow->Add(statusNote_, 1, wxALIGN_CENTER_VERTICAL);
    filesBox->Add(filesGrid, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, gap);
    filesBox->Add(statusRow, 0, wxEXPAND | wxALL, gap);
    for (wxTextCtrl* text : {folder_, disk_, program_})
        text->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
            if (!loading_) UpdateState();
        });
    browseFolder->Bind(wxEVT_BUTTON,
                       [this](wxCommandEvent&) { Browse(folder_, true, "Choose the folder with the DOS game's files"); });
    diskBrowse_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Browse(disk_, false, "Choose the Amiga disk image"); });
    browseProgram->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Browse(program_, false, "Choose testdrive-enhanced"); });

    // Buttons
    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    settingsButton_ = new wxButton(page, wxID_ANY, wxString::FromUTF8("Game &settings…"));
    settingsButton_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { OpenPage(TAB_VERSION); });
    buttons->Add(settingsButton_);
    play_ = new wxButton(page, wxID_ANY, "&Play");
    auto* close = new wxButton(page, wxID_CLOSE, "Close");
    buttons->AddStretchSpacer();
    buttons->Add(play_, 0, wxRIGHT, gap);
    buttons->Add(close);
    play_->SetDefault();
    play_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Play(); });
    close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { Close(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(filesBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateSettingsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(MARGIN), gap = FromDIP(GAP);

    // Keep the action row visible even if the notebook needs to scroll on a small display.
    viewport_ = new wxScrolledWindow(page, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL | wxHSCROLL);
    viewport_->SetScrollRate(gap, gap);
    settings_ = new wxNotebook(viewport_, wxID_ANY);
    settings_->AddPage(CreateVersionPage(settings_), "Version and Amiga");
    settings_->AddPage(CreateGraphicsPage(settings_), "Graphics");
    settings_->AddPage(CreateControlsPage(settings_), "Controls");
    settings_->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this](wxBookCtrlEvent& event) {
        viewport_->Scroll(0, 0);
        event.Skip();
    });
    auto* tabs = new wxBoxSizer(wxVERTICAL);
    tabs->Add(settings_, 1, wxEXPAND);
    viewport_->SetSizer(tabs);

    auto* buttons = new wxBoxSizer(wxHORIZONTAL);
    auto* defaults = new wxButton(page, wxID_ANY, "Reset to &defaults");
    defaults->SetToolTip("Reset all three tabs. Apply saves the defaults. Cancel undoes the reset.");
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ResetGameSettings(); });
    buttons->Add(defaults, 0, wxRIGHT, margin);
    buttons->AddStretchSpacer();
    buttons->Add(new wxStaticText(page, wxID_ANY, "Apply saves all tabs."), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, margin);
    apply_ = new wxButton(page, wxID_APPLY, "Apply");
    auto* cancel = new wxButton(page, wxID_CANCEL, "Cancel");
    cancel->SetToolTip("Discard changes on all tabs and return to the launcher (Esc).");
    buttons->Add(apply_, 0, wxRIGHT, gap);
    buttons->Add(cancel);
    apply_->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ApplyPage(); });
    cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { CancelPage(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(viewport_, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(buttons, 0, wxEXPAND | wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateVersionPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(MARGIN), gap = FromDIP(GAP), small = FromDIP(SMALL);
    auto* all = new wxBoxSizer(wxVERTICAL);

    auto* presets = new wxStaticBoxSizer(wxVERTICAL, page, "Version preset");
    auto* preset = presets->GetStaticBox();
    pc_ = new wxRadioButton(preset, wxID_ANY, "&PC", wxDefaultPosition, wxDefaultSize, wxRB_GROUP);
    amigaVersion_ = new wxRadioButton(preset, wxID_ANY, "&Amiga");
    auto* choices = new wxFlexGridSizer(2, gap, margin);
    choices->Add(pc_, 0, wxALIGN_CENTER_VERTICAL);
    choices->Add(new wxStaticText(preset, wxID_ANY, "Sets DOS rules and turns off Amiga features."), 0,
                 wxALIGN_CENTER_VERTICAL);
    choices->Add(amigaVersion_, 0, wxALIGN_CENTER_VERTICAL);
    choices->Add(new wxStaticText(preset, wxID_ANY, "Sets Amiga rules and restores your selected features below."), 0,
                 wxALIGN_CENTER_VERTICAL);
    presets->Add(choices, 0, wxALL, gap);
    all->Add(presets, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    auto choose = [this](wxCommandEvent&) {
        rules_->SetSelection(AmigaChosen() ? AMIGA_RULE : DOS_RULE);
        ShowVersion();
    };
    pc_->Bind(wxEVT_RADIOBUTTON, choose);
    amigaVersion_->Bind(wxEVT_RADIOBUTTON, choose);

    auto* row = new wxBoxSizer(wxHORIZONTAL);
    row->Add(new wxStaticText(page, wxID_ANY, "Game &rules"), 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    rules_ = new wxChoice(page, wxID_ANY);
    rules_->Append("DOS");
    rules_->Append("Amiga");
    rules_->SetToolTip("Override the preset for scoring, qualification and high scores.");
    rules_->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { ShowVersion(); });
    row->Add(rules_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, margin);
    rulesNote_ = new wxStaticText(page, wxID_ANY, "Use stage time limits and the Amiga high scores.");
    row->Add(rulesNote_, 1, wxALIGN_CENTER_VERTICAL);
    all->Add(row, 0, wxEXPAND | wxALL, margin);

    auto* box = new wxStaticBoxSizer(wxVERTICAL, page, "Amiga features");
    auto* fb = box->GetStaticBox();
    auto* top = new wxBoxSizer(wxHORIZONTAL);
    allAmiga_ = new wxCheckBox(fb, wxID_ANY, "A&ll features", wxDefaultPosition, wxDefaultSize, wxCHK_3STATE);
    allAmiga_->SetToolTip("Select all eleven features or clear them. Game rules stay the same.");
    allAmiga_->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
        // A mixed selection always becomes a full selection, regardless of the native checkbox cycle.
        bool select = false;
        for (auto* feature : features_) if (!feature->GetValue()) select = true;
        for (auto* feature : features_) feature->SetValue(select);
        UpdateAllBox();
    });
    top->Add(allAmiga_, 0, wxALIGN_CENTER_VERTICAL);
    top->AddStretchSpacer();
    featureStatus_ = new wxStaticText(fb, wxID_ANY, "PC keeps your selections for next time.");
    top->Add(featureStatus_, 0, wxALIGN_CENTER_VERTICAL);
    box->Add(top, 0, wxEXPAND | wxALL, gap);

    auto* columns = new wxBoxSizer(wxHORIZONTAL);
    auto group = [&](FeatureGroup kind, const wxString& title) {
        auto* column = new wxBoxSizer(wxVERTICAL);
        auto* heading = new wxStaticText(fb, wxID_ANY, title);
        heading->SetFont(fb->GetFont().Bold());
        column->Add(heading, 0, wxBOTTOM, small);
        for (int i = 0; i < AMIGA_FEATURE_COUNT; ++i) {
            const auto& option = AMIGA_FEATURES[i];
            if (option.group != kind) continue;
            auto* check = new wxCheckBox(fb, wxID_ANY, option.label);
            check->SetToolTip(option.tip);
            check->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { UpdateAllBox(); });
            features_[i] = check;
            column->Add(check, 0, wxTOP, small);
        }
        columns->Add(column, 1, wxEXPAND | wxLEFT | wxRIGHT, gap);
    };
    group(FeatureGroup::Presentation, "Menus and sound");
    group(FeatureGroup::Road, "Driving");
    group(FeatureGroup::Picture, "Graphics");
    box->Add(columns, 0, wxEXPAND | wxTOP | wxBOTTOM, gap);
    all->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT, margin);
    auto* diskNote = new wxStaticText(page, wxID_ANY,
        "Amiga rules or features require an Amiga disk. Choose it on the main screen.");
    all->Add(diskNote, 0, wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateGraphicsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(MARGIN), gap = FromDIP(GAP), small = FromDIP(SMALL);

    auto* windowBox = new wxStaticBoxSizer(wxVERTICAL, page, "Window");
    wxWindow* wb = windowBox->GetStaticBox();
    auto* windowGrid = new wxFlexGridSizer(2, gap, small);
    scale_ = ChoiceRow(wb, windowGrid, "&Window size:", "The window's size when the game starts. Alt+Enter switches "
                                                        "to full screen.");
    for (int s = MIN_SCALE; s <= MAX_SCALE; ++s) scale_->Append(wxString::Format(L"%d × %d", 320 * s, 240 * s));
    fullscreen_ = new wxCheckBox(wb, wxID_ANY, "Start in f&ull screen (Alt+Enter switches)");
    windowBox->Add(windowGrid, 0, wxLEFT | wxRIGHT | wxTOP, gap);
    windowBox->Add(fullscreen_, 0, wxALL, gap);

    auto* box = new wxStaticBoxSizer(wxVERTICAL, page, "Picture");
    wxWindow* pb = box->GetStaticBox();
    auto* grid = new wxFlexGridSizer(2, gap, small);
    resolution_ = ChoiceRow(pb, grid, "&Resolution:",
                            "The size of the road view the game draws, smoothed; the window shows it scaled to fit. "
                            "Lower it if driving stutters on an older computer.");
    for (int r = MIN_RES; r <= MAX_RES; ++r)
        resolution_->Append(wxString::Format(L"%d × %d%s", 320 * r, 200 * r, r == 1 ? " (original)" : ""));
    detail_ = ChoiceRow(pb, grid, "&Sprite detail:",
                        "Maximum: every car, sign and roadside object uses its largest, most detailed picture at "
                        "every distance. By distance: the picture the size of the object calls for.");
    detail_->Append("Maximum");
    detail_->Append("By distance");
    grid->Add(new wxStaticText(pb, wxID_ANY, "&Frame rate:"), 0, wxALIGN_CENTER_VERTICAL);
    auto* rateRow = new wxBoxSizer(wxHORIZONTAL);
    frameRate_ = new wxSpinCtrl(pb, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(64), -1),
                                wxSP_ARROW_KEYS, 0, MAX_FRAME_RATE, 60);
    frameRate_->SetToolTip("Frames a second while driving; 0 draws as fast as the computer can.");
    rateRow->Add(frameRate_, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, gap);
    rateRow->Add(new wxStaticText(pb, wxID_ANY, "frames a second"), 0, wxALIGN_CENTER_VERTICAL);
    grid->Add(rateRow, 0, wxALIGN_CENTER_VERTICAL);
    crt_ = ChoiceRow(pb, grid, "CR&T shader (Retro Crisis):",
                     "Low Res shows stronger scanlines. High Res gives a sharper picture. "
                     "Dirty blends dithered colors more than Clean. Works with both PC and Amiga. "
                     "Press F12 in the game to cycle shaders without changing this setting.");
    for (const auto& preset : CRT_PRESETS) crt_->Append(preset.label);
    if (!CRT_AVAILABLE) {
        crt_->SetToolTip("This build does not include CRT shaders.");
        crt_->Disable();
    }
    box->Add(grid, 0, wxALL, gap);

    auto* defaults = new wxButton(page, wxID_ANY, "Reset &graphics");
    defaults->SetToolTip("Restore the default window and picture settings.");
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ResetGraphics(); });

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(windowBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(box, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);
    all->Add(defaults, 0, wxALL, margin);
    page->SetSizer(all);
    return page;
}

wxWindow* LauncherFrame::CreateControlsPage(wxWindow* parent) {
    auto* page = new wxPanel(parent);
    const int margin = FromDIP(MARGIN), gap = FromDIP(GAP), small = FromDIP(SMALL);
    auto* all = new wxBoxSizer(wxVERTICAL);
    auto* input = new wxBoxSizer(wxHORIZONTAL);
    mouse_ = new wxCheckBox(page, wxID_ANY, "&Mouse controls");
    mouse_->SetToolTip("Steer with the pointer. Hold the left button on the road to accelerate. "
                       "Use the dashboard buttons to shift or brake.");
    biosKeys_ = new wxCheckBox(page, wxID_ANY, "Original &keyboard handling");
    biosKeys_->SetToolTip("Use the original key repeat instead of continuous input while a key is held.");
    input->Add(mouse_, 0, wxRIGHT, margin);
    input->Add(biosKeys_);
    all->Add(input, 0, wxLEFT | wxRIGHT | wxTOP, margin);

    wxStaticBoxSizer* boxes[keys::GROUP_COUNT];
    wxFlexGridSizer* grids[keys::GROUP_COUNT];
    for (int g = 0; g < keys::GROUP_COUNT; ++g) {
        boxes[g] = new wxStaticBoxSizer(wxVERTICAL, page, keys::GROUP_TITLES[g]);
        grids[g] = new wxFlexGridSizer(2, small, gap);
        grids[g]->AddGrowableCol(1);
        boxes[g]->Add(grids[g], 0, wxEXPAND | wxALL, gap);
    }
    for (int i = 0; i < keys::ACTION_COUNT; ++i) {
        const keys::Action& a = keys::ACTIONS[i];
        wxWindow* box = boxes[a.group]->GetStaticBox();
        grids[a.group]->Add(new wxStaticText(box, wxID_ANY, a.label), 0, wxALIGN_CENTER_VERTICAL);
        auto* button = new wxButton(box, wxID_ANY, wxEmptyString, wxDefaultPosition, wxSize(FromDIP(120), -1));
        button->Bind(wxEVT_BUTTON, [this, i](wxCommandEvent&) { ChangeKey(i); });
        grids[a.group]->Add(button, 0, wxEXPAND);
        keyButtons_.push_back(button);
    }
    auto* columns = new wxBoxSizer(wxHORIZONTAL);
    columns->Add(boxes[keys::DRIVING], 1, wxEXPAND);
    columns->Add(boxes[keys::GAME], 1, wxEXPAND | wxLEFT, margin);
    all->Add(columns, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);

    auto* fixed = new wxStaticBoxSizer(wxVERTICAL, page, "Fixed shortcuts");
    auto* grid = new wxFlexGridSizer(4, small, gap);
    for (int i = 0; i < keys::FIXED_COUNT; ++i) {
        auto* box = fixed->GetStaticBox();
        grid->Add(new wxStaticText(box, wxID_ANY, keys::FIXED[i].keys));
        grid->Add(new wxStaticText(box, wxID_ANY, keys::FIXED[i].what), 0, wxRIGHT, margin);
    }
    fixed->Add(grid, 0, wxALL, gap);
    all->Add(fixed, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, margin);

    auto* defaults = new wxButton(page, wxID_ANY, "Reset &keys");
    defaults->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ResetKeys(); });

    auto* actions = new wxBoxSizer(wxHORIZONTAL);
    actions->Add(defaults, 0, wxRIGHT, margin);
    actions->Add(new wxStaticText(page, wxID_ANY, "Click a key to change it. Menus and name entry keep their own keys."),
                 0, wxALIGN_CENTER_VERTICAL);
    all->Add(actions, 0, wxALL, margin);
    page->SetSizer(all);
    return page;
}

void LauncherFrame::CreateMenus() {
    auto* file = new wxMenu;
    file->Append(wxID_PREFERENCES, wxString::FromUTF8("&Preferences…"));
    file->AppendSeparator();
    file->Append(wxID_EXIT, "E&xit\tAlt+F4");
    auto* settingsMenu = new wxMenu;
    settingsMenu->Append(ID_VERSION, "&Version and Amiga");
    settingsMenu->Append(ID_GRAPHICS, "&Graphics");
    settingsMenu->Append(ID_CONTROLS, "&Controls");

    auto* bar = new wxMenuBar;
    bar->Append(file, "&File");
    bar->Append(settingsMenu, "&Game settings");
#ifndef __WXMSW__
    auto* about = new wxMenu;
    about->Append(ID_ABOUT, wxString::FromUTF8("&About ") + APP_TITLE + wxString::FromUTF8("…"));
    bar->Append(about, "A&bout");
#endif
    SetMenuBar(bar);
#ifdef __WXMSW__
    // A top-level About item that acts straight away, which wxWidgets menus
    // can't express; MSWWindowProc handles its command.
    const HMENU native = static_cast<HMENU>(bar->GetHMenu());
    AppendMenuW(native, MF_STRING, ID_ABOUT, L"A&bout");
    DrawMenuBar(static_cast<HWND>(GetHWND()));
#endif

    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Close(); }, wxID_EXIT);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { Preferences(); }, wxID_PREFERENCES);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(TAB_VERSION); }, ID_VERSION);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(TAB_GRAPHICS); }, ID_GRAPHICS);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { OpenPage(TAB_CONTROLS); }, ID_CONTROLS);
    Bind(wxEVT_MENU, [this](wxCommandEvent&) { About(); }, ID_ABOUT);
}

#ifdef __WXMSW__
WXLRESULT LauncherFrame::MSWWindowProc(WXUINT msg, WXWPARAM wParam, WXLPARAM lParam) {
    if (msg == WM_COMMAND && LOWORD(wParam) == ID_ABOUT && lParam == 0) {
        CallAfter([this] { About(); });
        return 0;
    }
    return wxFrame::MSWWindowProc(msg, wParam, lParam);
}
#endif

bool LauncherFrame::AmigaChosen() const { return amigaVersion_->GetValue(); }

bool LauncherFrame::NeedsAmigaDisk() const {
    if (rules_->GetSelection() == AMIGA_RULE) return true;
    if (!AmigaChosen()) return false;
    for (auto* feature : features_) if (feature->GetValue()) return true;
    return false;
}

void LauncherFrame::ShowVersion() {
    const bool amiga = AmigaChosen();
    const bool showDisk = amiga || NeedsAmigaDisk();
    diskLabel_->Show(showDisk);
    disk_->Show(showDisk);
    diskBrowse_->Show(showDisk);
    rulesNote_->SetLabel(rules_->GetSelection() == AMIGA_RULE
                             ? "Use stage time limits and the Amiga high scores."
                             : "Average at least 50 mph and use the DOS high scores.");
    allAmiga_->Enable(amiga);
    for (auto* feature : features_) feature->Enable(amiga);
    UpdateAllBox();
    if (book_->GetSelection() == PAGE_MAIN) {
        UpdateState();
        FitPage();
    }
}

void LauncherFrame::UpdateAllBox() {
    int on = 0;
    for (auto* feature : features_) if (feature->GetValue()) ++on;
    allAmiga_->Set3StateValue(on == 0 ? wxCHK_UNCHECKED :
                                on == AMIGA_FEATURE_COUNT ? wxCHK_CHECKED : wxCHK_UNDETERMINED);
    if (AmigaChosen())
        featureStatus_->SetLabel(wxString::Format("%d of %d active", on, AMIGA_FEATURE_COUNT));
    else
        featureStatus_->SetLabel("Off for PC. Your selections are kept.");
    settings_->GetPage(TAB_VERSION)->Layout();
}

void LauncherFrame::UpdateState() {
    const wxString dir = settings::ResolvePath(folder_->GetValue());
    const wxString program = settings::ResolvePath(program_->GetValue());
    const bool needsDisk = NeedsAmigaDisk();
    const wxString missing = MissingGameFile(dir);
    const wxString disk = needsDisk ? FindAmigaDisk(settings::ResolvePath(disk_->GetValue())) : wxString();
    const bool haveProgram = wxFileName::FileExists(program);
    wxString note;
    if (!missing.empty())
        note = wxString::Format("The game folder needs the DOS game's files: %s is missing.", missing);
    else if (needsDisk && disk.empty())
        note = "The Amiga disk isn't there: choose the .adf, or a folder with it or with the disk's files.";
    else if (!haveProgram)
        note = wxString::Format("%s isn't there.", wxFileName(program).GetFullName());
    else if (needsDisk)
        note = wxString::Format("Found TDEGA.EXE and %s.", disk);
    else
        note = "Found TDEGA.EXE.";
    const bool ok = missing.empty() && haveProgram && (!needsDisk || !disk.empty());
    statusIcon_->Show(!ok);
    SetStatus(statusNote_, statusIcon_, note);
    play_->Enable(ok);
    play_->GetParent()->Layout();
}

void LauncherFrame::Browse(wxTextCtrl* text, bool folder, const wxString& title) {
    if (folder) {
        wxDirDialog dialog(this, title, settings::ResolvePath(text->GetValue()), wxDD_DEFAULT_STYLE | wxDD_DIR_MUST_EXIST);
        if (dialog.ShowModal() == wxID_OK) text->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
        return;
    }
    wxFileName current(settings::ResolvePath(text->GetValue()));
    const bool disk = text == disk_;
#ifdef __WXMSW__
    const char* const filter = disk ? "Amiga disk images (*.adf)|*.adf;*.ADF|All files (*.*)|*.*"
                                    : "Programs (*.exe)|*.exe|All files (*.*)|*.*";
#else
    const char* const filter = disk ? "Amiga disk images (*.adf)|*.adf;*.ADF|All files|*" : "All files|*";
#endif
    const wxString start = wxFileName::DirExists(current.GetFullPath()) ? current.GetFullPath() : current.GetPath();
    wxFileDialog dialog(this, title, start, current.GetFullName(), filter, wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dialog.ShowModal() == wxID_OK) text->SetValue(dialog.GetPath());  // raises wxEVT_TEXT
}

void LauncherFrame::Play() {
    if (book_->GetSelection() != PAGE_MAIN) return;
    Save();
    GameOptions options;
    options.program = settings::ResolvePath(program_->GetValue());
    options.gameDir = settings::ResolvePath(folder_->GetValue());
    options.scale = scale_->GetSelection() + MIN_SCALE;
    options.fullscreen = fullscreen_->GetValue();
    options.biosKeys = biosKeys_->GetValue();
    options.mouse = mouse_->GetValue();
    options.resScale = look_.resScale;
    options.spriteMax = look_.spriteMax;
    options.frameRate = look_.frameRate;
    if (CRT_AVAILABLE && look_.crt != 0) options.crt = CRT_PRESETS[look_.crt].name;
    options.keys = keys::Argument(bindings_);
    if (AmigaChosen()) {
        for (int i = 0; i < AMIGA_FEATURE_COUNT; ++i) {
            if (!features_[i]->GetValue()) continue;
            if (!options.amiga.empty()) options.amiga += ",";
            options.amiga += AMIGA_FEATURES[i].name;
        }
    }
    options.rules = rules_->GetSelection() == AMIGA_RULE ? "amiga" : "dos";
    if (NeedsAmigaDisk()) options.amigaDisk = settings::ResolvePath(disk_->GetValue());
    wxString error;
    if (!LaunchGame(options, error)) wxMessageBox(error, APP_TITLE, wxOK | wxICON_ERROR, this);
}

void LauncherFrame::Save() {
    SavePath("GameFolder", folder_->GetValue(), DefaultGameDir());
    SavePath("AmigaDisk", disk_->GetValue(), DefaultAmigaDisk());
    SavePath("Program", program_->GetValue(), DefaultProgram());
    settings::SetString(SECTION, "Version", AmigaChosen() ? "amiga" : "pc");
    settings::SetInt(SECTION, "Rules", rules_->GetSelection());
    settings::SetInt(SECTION, "Scale", scale_->GetSelection() + MIN_SCALE);
    settings::SetInt(SECTION, "Fullscreen", fullscreen_->GetValue() ? 1 : 0);
    settings::SetInt(SECTION, "BiosKeys", biosKeys_->GetValue() ? 1 : 0);
    settings::SetInt(SECTION, "Mouse", mouse_->GetValue() ? 1 : 0);
    for (int i = 0; i < AMIGA_FEATURE_COUNT; ++i)
        settings::SetInt(SECTION, AMIGA_FEATURES[i].setting, features_[i]->GetValue() ? 1 : 0);
    SaveLook(look_);
    settings::SaveWindowPosition(SECTION, this);
    FlushSettings();
}

void LauncherFrame::FlushSettings() {
    if (settings::Flush()) {
        saveWarningShown_ = false;
    } else if (!saveWarningShown_) {
        saveWarningShown_ = true;
        wxMessageBox("Could not save settings.ini beside the launcher.\n\n"
                     "Your changes still work for this session. Check that the launcher folder is writable.",
                     APP_TITLE, wxOK | wxICON_WARNING, this);
    }
}

void LauncherFrame::Preferences() {
    wxDialog dialog(this, wxID_ANY, "Preferences");
    auto* all = new wxBoxSizer(wxVERTICAL);
    auto* topmost = new wxCheckBox(&dialog, wxID_ANY, "Always on &top");
    topmost->SetValue(topmost_);
    topmost->SetToolTip("Keep the launcher above other windows.");
    all->Add(topmost, 0, wxALL, dialog.FromDIP(12));
    all->Add(dialog.CreateStdDialogButtonSizer(wxOK | wxCANCEL), 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM,
             dialog.FromDIP(12));
    dialog.SetSizerAndFit(all);
    dialog.SetMinSize(wxSize(dialog.FromDIP(300), -1));
    dialog.Fit();
    dialog.CentreOnParent();
    topmost->SetFocus();
    if (dialog.ShowModal() != wxID_OK) return;
    if (topmost->GetValue() != topmost_) SetTopmost(topmost->GetValue());
}

void LauncherFrame::SetTopmost(bool on) {
    topmost_ = on;
    const long style = GetWindowStyleFlag();
    SetWindowStyleFlag(on ? style | wxSTAY_ON_TOP : style & ~wxSTAY_ON_TOP);
    settings::SetInt("Preferences", "AlwaysOnTop", on ? 1 : 0);
    FlushSettings();
}

void LauncherFrame::FitPage() {
    auto* page = book_->GetCurrentPage();
    page->InvalidateBestSize();
    wxSize size = page->GetBestSize();
    if (book_->GetSelection() == PAGE_SETTINGS) {
        const wxSize tabs = settings_->GetBestSize();
        size = wxSize(wxMax(FromDIP(SETTINGS_WIDTH), tabs.x + FromDIP(2 * MARGIN)),
                      tabs.y + FromDIP(3 * MARGIN) + apply_->GetBestSize().y);
    } else {
        size.x = wxMax(FromDIP(PAGE_WIDTH), size.x);
    }
    const wxRect area = wxDisplay(this).GetClientArea();
    const wxSize chrome = GetSize() - GetClientSize();
    if (!area.IsEmpty()) size.DecTo(area.GetSize() - chrome);
    SetClientSize(size);
    Layout();
    page->Layout();
    if (book_->GetSelection() == PAGE_SETTINGS) viewport_->FitInside();
    if (IsShown() && !area.IsEmpty()) {
        const wxPoint pos = GetPosition();
        const wxSize frame = GetSize();
        Move(wxMax(area.x, wxMin(pos.x, area.GetRight() + 1 - frame.x)),
             wxMax(area.y, wxMin(pos.y, area.GetBottom() + 1 - frame.y)));
    }
}

void LauncherFrame::OpenPage(int tab) {
    if (book_->GetSelection() == PAGE_MAIN) {
        edited_ = bindings_;
        ShowEditedKeys();
        ShowLook(look_);
        opened_.Clear();
        for (size_t i = 0; i < settings_->GetPageCount(); ++i)
            opened_.Take(settings_->GetPage(i));
        book_->ChangeSelection(PAGE_SETTINGS);
        SetDefaultItem(apply_);
        FitPage();
        viewport_->Scroll(0, 0);
    }
    settings_->SetSelection(tab);
    settings_->SetFocus();
}

void LauncherFrame::ResetGameSettings() {
    // Change only the pending edits. Apply and Cancel still own the whole session.
    pc_->SetValue(true);
    rules_->SetSelection(DOS_RULE);
    for (auto* feature : features_) feature->SetValue(true);
    ShowVersion();
    ResetGraphics();
    mouse_->SetValue(false);
    biosKeys_->SetValue(false);
    ResetKeys();
}

void LauncherFrame::ResetGraphics() {
    ShowLook(Look());
    scale_->SetSelection(DEFAULT_SCALE - MIN_SCALE);
    fullscreen_->SetValue(false);
}

void LauncherFrame::ResetKeys() {
    edited_ = keys::Defaults();
    ShowEditedKeys();
}

void LauncherFrame::ApplyPage() {
    if (book_->GetSelection() != PAGE_SETTINGS) return;
    look_ = EditedLook();
    if (bindings_ != edited_) {
        bindings_ = edited_;
        keys::Save(bindings_);
    }
    Save();
    ClosePage();
}

void LauncherFrame::CancelPage() {
    if (book_->GetSelection() != PAGE_SETTINGS) return;
    opened_.Restore();
    edited_ = bindings_;
    ShowEditedKeys();
    ClosePage();
}

void LauncherFrame::ClosePage() {
    opened_.Clear();
    book_->ChangeSelection(PAGE_MAIN);
    SetDefaultItem(play_);
    ShowVersion();
    if (play_->IsEnabled()) play_->SetFocus();
    else settingsButton_->SetFocus();
}

void LauncherFrame::ShowLook(const Look& look) {
    resolution_->SetSelection(look.resScale - MIN_RES);
    detail_->SetSelection(look.spriteMax ? 0 : 1);
    frameRate_->SetValue(look.frameRate);
    crt_->SetSelection(look.crt);
}

Look LauncherFrame::EditedLook() const {
    Look look;
    look.resScale = resolution_->GetSelection() + MIN_RES;
    look.spriteMax = detail_->GetSelection() == 0;
    look.frameRate = frameRate_->GetValue();
    const int crt = crt_->GetSelection();
    if (crt > 0 && crt < CRT_COUNT) look.crt = crt;
    return look;
}

void LauncherFrame::ShowEditedKeys() {
    for (int i = 0; i < keys::ACTION_COUNT; ++i) {
        const wxString name = keys::Name(edited_[i]);
        // Buttons treat '&' as a mnemonic marker.
        wxString label = name;
        label.Replace("&", "&&");
        keyButtons_[i]->SetLabel(label);
        keyButtons_[i]->SetToolTip(wxString::Format("%s: %s. Click to change it.", keys::ACTIONS[i].label, name));
        // A key that differs from the game's own stands out.
        wxFont font = keyButtons_[i]->GetParent()->GetFont();
        if (edited_[i] != keys::ACTIONS[i].def) font.MakeBold();
        keyButtons_[i]->SetFont(font);
    }
    settings_->GetPage(TAB_CONTROLS)->Layout();
}

void LauncherFrame::ChangeKey(int action) {
    const keys::Action& a = keys::ACTIONS[action];
    const int key = keys::AskKey(this, a.label);
    const auto confirm = [&](int other) {
        const wxString question = wxString::Format(
            "%s is already the key for %s.\n\nUse it for %s instead? %s will have no key.", keys::Name(key),
            keys::ACTIONS[other].label, a.label, keys::ACTIONS[other].label);
        return wxMessageBox(question, "Key bindings", wxYES_NO | wxICON_QUESTION, this) == wxYES;
    };
    if (keys::Reassign(edited_, action, key, confirm)) ShowEditedKeys();
}

void LauncherFrame::About() {
    const wxString title = wxString("About ") + APP_TITLE;
    const wxString heading = "OptiDrive " APP_VERSION_TEXT;
    const wxString blurb = "Starts testdrive-enhanced, Test Drive (Accolade, 1987) on SDL3 with a smooth, "
                           "high-resolution road view, and the Amiga release's features to mix in.";
#ifdef __WXMSW__
    // The Windows task dialog.
    const wxString content = wxString::Format(
        "%s\n\n"
        "Author: Krzysztof Kania\n"
        "Website: <a href=\"%s\">kkania.com</a>\n"
        "Source: <a href=\"%s\">github.com/kylofon/testdrive-enhanced</a>\n"
        "Support: <a href=\"%s\">buymeacoffee.com/krzysztofkania</a>\n"
        "OptiDrive fork: <a href=\"%s\">github.com/OptiBunny/OptiDrive</a>",
        blurb, WEBSITE, SOURCE, SUPPORT, OPTIDRIVE_SOURCE);
    wxIcon icon;
    icon.CopyFromBitmap(AppBitmap(FromDIP(32)));
    TASKDIALOGCONFIG dialog{};
    dialog.cbSize = sizeof dialog;
    dialog.hwndParent = static_cast<HWND>(GetHWND());
    dialog.dwFlags = TDF_ENABLE_HYPERLINKS | TDF_USE_HICON_MAIN | TDF_ALLOW_DIALOG_CANCELLATION |
                     TDF_POSITION_RELATIVE_TO_WINDOW;
    dialog.dwCommonButtons = TDCBF_OK_BUTTON;
    dialog.pszWindowTitle = title.wc_str();
    dialog.hMainIcon = static_cast<HICON>(icon.GetHICON());
    dialog.pszMainInstruction = heading.wc_str();
    dialog.pszContent = content.wc_str();
    dialog.pfCallback = AboutCallback;
    TaskDialogIndirect(&dialog, nullptr, nullptr, nullptr);
#else
    wxDialog dialog(this, wxID_ANY, title);
    auto* body = new wxBoxSizer(wxHORIZONTAL);
    body->Add(new wxStaticBitmap(&dialog, wxID_ANY, AppBitmap(dialog.FromDIP(48))), 0, wxALL, dialog.FromDIP(12));

    auto* text = new wxBoxSizer(wxVERTICAL);
    auto* headingText = new wxStaticText(&dialog, wxID_ANY, heading);
    headingText->SetFont(dialog.GetFont().Bold().Scaled(1.3f));
    text->Add(headingText, 0, wxBOTTOM, dialog.FromDIP(8));
    text->Add(new wxStaticText(&dialog, wxID_ANY, blurb), 0, wxBOTTOM, dialog.FromDIP(12));
    text->Add(new wxStaticText(&dialog, wxID_ANY, "Author: Krzysztof Kania"));
    AddLink(&dialog, text, "Website:", "kkania.com", WEBSITE);
    AddLink(&dialog, text, "Source:", "github.com/kylofon/testdrive-enhanced", SOURCE);
    AddLink(&dialog, text, "Support:", "buymeacoffee.com/krzysztofkania", SUPPORT);
    AddLink(&dialog, text, "OptiDrive fork:", "github.com/OptiBunny/OptiDrive", OPTIDRIVE_SOURCE);
    body->Add(text, 1, wxTOP | wxRIGHT | wxBOTTOM, dialog.FromDIP(12));

    auto* all = new wxBoxSizer(wxVERTICAL);
    all->Add(body, 1, wxEXPAND);
    all->Add(dialog.CreateStdDialogButtonSizer(wxOK), 0, wxEXPAND | wxALL, dialog.FromDIP(8));
    dialog.SetSizerAndFit(all);
    dialog.CentreOnParent();
    dialog.ShowModal();
#endif
}
