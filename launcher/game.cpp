// game.cpp -- the files the game needs, the Amiga features and starting the game.
#include "game.h"

#include <wx/dir.h>
#include <wx/filename.h>
#include <wx/log.h>
#include <wx/stdpaths.h>
#include <wx/utils.h>

#include <string>
#include <vector>

const AmigaFeature AMIGA_FEATURES[] = {
    {"intro", "AmigaIntro", "&Intro", "The Amiga title sequence instead of the DOS one.", FeatureGroup::Presentation},
    {"menu", "AmigaMenu", "&Menus and stations",
     "The Amiga car selection, showroom, gas station and play-again menu.", FeatureGroup::Presentation},
    {"dashboards", "AmigaDashboards", "Das&hboards",
     "The Amiga cockpits: each car's dashboard, gauges, steering wheel and gear knob, with the roof, the window "
     "post, the hood and the mirror; the road fills the screen above them.", FeatureGroup::Picture},
    {"music", "AmigaMusic", "M&usic",
     "The Amiga songs, on an emulated Paula, instead of the PC speaker's.", FeatureGroup::Presentation},
    {"projection", "AmigaProjection", "Road pro&jection",
     "The road's shape as the Amiga draws it: gentler bends and crests, turning up to 90 degrees.",
     FeatureGroup::Picture},
    {"sky", "AmigaSky", "S&ky",
     "The Amiga's blue sky with drifting clouds instead of the mountains.", FeatureGroup::Picture},
    {"cliffs", "AmigaCliffs", "Cli&ffs", "The Amiga's brown rock face.", FeatureGroup::Picture},
    {"traffic", "AmigaTraffic", "&Traffic speed",
     "Cars start at different speeds. After the first sign they follow the speed limit, with the RX-7 a quarter "
     "faster in your direction. Some traffic slows in the outer lane on wide roads.", FeatureGroup::Road},
    {"cops", "AmigaCops", "P&olice",
     "The Amiga police: a radar trap goes off at more than 15 mph over the limit, and the patrol car comes from "
     "further back at a steady 108 mph or more, tails you, passes you and stops you, but never near the end of a "
     "stage.", FeatureGroup::Road},
    {"wide-roads", "AmigaWideRoads", "&Wide roads",
     "Parts of the first two stages widen to two lanes in your direction. Dashed lines mark the passing lane.",
     FeatureGroup::Road},
    {"signs", "AmigaSigns", "Road &signs",
     "The Amiga's road signs and poles, with its speed limits of 30, 55 and 65 mph and the passing-lane and "
     "merge signs.", FeatureGroup::Road},
};
const int AMIGA_FEATURE_COUNT = static_cast<int>(sizeof AMIGA_FEATURES / sizeof AMIGA_FEATURES[0]);

namespace {

// The game starts in the program's directory. Resolve relative paths here and omit
// optional trailing separators so a Windows backslash cannot escape a closing quote.
wxString GamePath(const wxString& path) {
    wxFileName name(path);
    name.Normalize(wxPATH_NORM_ABSOLUTE);
    return name.IsDir() ? name.GetPath() : name.GetFullPath();
}

// A file of `dir` whose name matches `name` as written, in upper or in lower case (case matters outside
// Windows); empty if there is none.
wxString FindFile(const wxString& dir, const wxString& name) {
    for (const wxString& n : {name, name.Upper(), name.Lower()}) {
        const wxString path = wxFileName(dir, n).GetFullPath();
        if (wxFileName::FileExists(path)) return path;
    }
    return wxString();
}

}  // namespace

wxString LauncherDir() { return wxFileName(wxStandardPaths::Get().GetExecutablePath()).GetPath(); }

wxString DefaultGameDir() { return wxFileName(LauncherDir(), "Game").GetFullPath(); }
wxString DefaultAmigaDisk() { return wxFileName(LauncherDir(), "Game Amiga").GetFullPath(); }

wxString DefaultProgram() {
    wxFileName name(LauncherDir(), "testdrive-enhanced");
#ifdef __WXMSW__
    name.SetExt("exe");
#endif
    return name.GetFullPath();
}

wxString MissingGameFile(const wxString& dir) {
    if (dir.empty() || !wxFileName::DirExists(dir)) return "TDEGA.EXE";
    for (const char* name : {"TDEGA.EXE", "CARS.TXT", "TDSND.SND"})
        if (FindFile(dir, name).empty()) return name;
    wxDir folder(dir);
    wxString pes;
    if (!folder.IsOpened() || !(folder.GetFirst(&pes, "*.PES", wxDIR_FILES) || folder.GetFirst(&pes, "*.pes", wxDIR_FILES)))
        return "the *.PES files";
    return wxString();
}

wxString FindAmigaDisk(const wxString& path) {
    if (path.empty()) return wxString();
    if (wxFileName::FileExists(path)) {
        wxFileName name(path);
        return name.GetExt().CmpNoCase("adf") == 0 ? name.GetFullName() : wxString();
    }
    if (!wxFileName::DirExists(path)) return wxString();
    if (!FindFile(path, "td").empty()) return "td";
    wxDir folder(path);
    wxString adf;
    // Match the game's case-insensitive lookup on case-sensitive filesystems too.
    if (folder.IsOpened() && folder.GetFirst(&adf, wxEmptyString, wxDIR_FILES)) {
        do {
            if (wxFileName(adf).GetExt().CmpNoCase("adf") == 0) return adf;
        } while (folder.GetNext(&adf));
    }
    return wxString();
}

bool LaunchGame(const GameOptions& o, wxString& error) {
    if (!wxFileName::FileExists(o.program)) {
        error = wxString::Format("The game's program isn't there:\n\n%s", o.program);
        return false;
    }
    std::vector<wxString> args{o.program,
                               "--game-dir", GamePath(o.gameDir),
                               "--scale", wxString::Format("%d", o.scale),
                               "--res-scale", wxString::Format("%d", o.resScale),
                               "--sprite-detail", o.spriteMax ? "max" : "auto",
                               "--frame-rate", wxString::Format("%d", o.frameRate)};
    if (o.fullscreen) args.push_back("--fullscreen");
    if (o.biosKeys) args.push_back("--bios-keys");
    if (o.mouse) args.push_back("--mouse");
    if (!o.crt.empty()) args.insert(args.end(), {"--crt", o.crt});
    if (!o.keys.empty()) args.insert(args.end(), {"--keys", o.keys});
    if (!o.amiga.empty()) args.insert(args.end(), {"--amiga", o.amiga});
    if (!o.amigaDisk.empty()) args.insert(args.end(), {"--amiga-disk", GamePath(o.amigaDisk)});
    if (!o.rules.empty()) args.insert(args.end(), {"--rules", o.rules});

    std::vector<std::wstring> wide;
    for (const wxString& a : args) wide.push_back(a.ToStdWstring());
    std::vector<const wchar_t*> argv;
    for (const std::wstring& w : wide) argv.push_back(w.c_str());
    argv.push_back(nullptr);

    wxExecuteEnv env;  // an empty variable map: the game inherits the launcher's environment
    env.cwd = wxFileName(o.program).GetPath();
    long pid;
    {
        wxLogNull quiet;  // wxExecute would show its own error box
        pid = wxExecute(argv.data(), wxEXEC_ASYNC, nullptr, &env);
    }
    if (pid == 0) {
        error = wxString::Format("Couldn't start %s.\n\n%s", wxFileName(o.program).GetFullName(),
                                 wxSysErrorMsgStr(wxSysErrorCode()));
        return false;
    }
    return true;
}
