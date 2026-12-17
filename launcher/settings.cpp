// settings.cpp -- settings.ini, read and written with wxFileConfig.
#include "settings.h"
#include "game.h"

#include <wx/display.h>
#include <wx/fileconf.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/toplevel.h>

#include <algorithm>

namespace settings {
namespace {

// Supply the absolute file name even when started from a shortcut or another folder.
wxFileConfig& Config() {
    static wxFileConfig* config = [] {
        auto* file = new wxFileConfig(
            wxEmptyString, wxEmptyString, wxFileName(LauncherDir(), "settings.ini").GetFullPath(), wxEmptyString,
            wxCONFIG_USE_LOCAL_FILE | wxCONFIG_USE_NO_ESCAPE_CHARACTERS);
        file->SetExpandEnvVars(false);  // Keep literal dollar signs in file and folder names.
        return file;
    }();
    return *config;
}

wxString Path(const wxString& section, const wxString& key) { return "/" + section + "/" + key; }

}  // namespace

wxString ResolvePath(const wxString& path) {
    if (path.empty()) return {};
    if (path == ".") return LauncherDir();
    wxFileName name(path);
    return name.MakeAbsolute(LauncherDir()) ? name.GetFullPath() : path;
}

wxString StoredPath(const wxString& path, const wxString& defaultPath) {
    if (path.empty()) return {};
    const wxFileName name(ResolvePath(path));
    if (name.SameAs(wxFileName(defaultPath))) return {};

    const wxString root = LauncherDir();
    if (name.SameAs(wxFileName(root)) || name.SameAs(wxFileName::DirName(root))) return ".";

    // Keep custom files inside the portable folder with it. External paths stay absolute.
    wxFileName relative(name);
    if (relative.MakeRelativeTo(root) &&
        (relative.GetDirs().empty() || relative.GetDirs()[0] != "..") && relative.GetFullName() != "..")
        return relative.GetFullPath();
    return name.GetFullPath();
}

bool Flush() {
    wxLogNull quiet;  // Report one actionable warning in the launcher if the write fails.
    return Config().Flush();
}

// "left,top"
void SaveWindowPosition(const wxString& key, wxTopLevelWindow* window) {
    if (window->IsIconized()) return;
    const wxPoint at = window->GetPosition();
    SetString("Windows", key, wxString::Format("%d,%d", at.x, at.y));
}

bool RestoreWindowPosition(const wxString& key, wxTopLevelWindow* window) {
    const wxString pos = GetString("Windows", key, "");
    int x = 0, y = 0;
    if (!pos.BeforeFirst(',').ToInt(&x) || !pos.AfterFirst(',').ToInt(&y)) return false;

    // Keep the entire launcher in the work area, including Play and the settings buttons.
    // Use wide arithmetic for coordinates saved on another machine or display layout.
    const wxSize size = window->GetSize();
    const auto overlap = [](long long a, int length, long long b, int extent) {
        return std::min(a + length, b + extent) - std::max(a, b);
    };
    long long best = 0;
    wxRect area;
    for (unsigned i = 0, count = wxDisplay::GetCount(); i < count; i++) {
        const wxRect work = wxDisplay(i).GetClientArea();
        const auto w = overlap(x, size.x, work.x, work.width);
        const auto h = overlap(y, size.y, work.y, work.height);
        if (w > 0 && h > 0 && w * h > best) {
            area = work;
            best = w * h;
        }
    }
    if (!best) return false;
    window->Move(std::clamp(x, area.x, area.x + std::max(0, area.width - size.x)),
                 std::clamp(y, area.y, area.y + std::max(0, area.height - size.y)), wxSIZE_ALLOW_MINUS_ONE);
    return true;
}

int GetInt(const wxString& section, const wxString& key, int fallback) {
    return static_cast<int>(Config().ReadLong(Path(section, key), fallback));
}

void SetInt(const wxString& section, const wxString& key, int value) {
    Config().Write(Path(section, key), static_cast<long>(value));
}

wxString GetString(const wxString& section, const wxString& key, const wxString& fallback) {
    return Config().Read(Path(section, key), fallback);
}

void SetString(const wxString& section, const wxString& key, const wxString& value) {
    Config().Write(Path(section, key), value);
}

}  // namespace settings
