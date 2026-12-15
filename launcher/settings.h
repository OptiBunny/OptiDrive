// settings.h -- portable settings.ini beside the launcher executable.
#pragma once

#include <wx/string.h>

class wxTopLevelWindow;

namespace settings {

// Relative paths in the settings and file fields start at the launcher directory.
wxString ResolvePath(const wxString& path);
wxString StoredPath(const wxString& path, const wxString& defaultPath);

// Commit a complete group of changes together.
bool Flush();

// Remembers where a window is.
void SaveWindowPosition(const wxString& key, wxTopLevelWindow* window);

// Moves a window to where it was. Returns false, leaving it alone, if nothing
// usable was saved or no monitor covers that place any more.
bool RestoreWindowPosition(const wxString& key, wxTopLevelWindow* window);

int GetInt(const wxString& section, const wxString& key, int fallback);
void SetInt(const wxString& section, const wxString& key, int value);

wxString GetString(const wxString& section, const wxString& key, const wxString& fallback);
void SetString(const wxString& section, const wxString& key, const wxString& value);

}  // namespace settings
