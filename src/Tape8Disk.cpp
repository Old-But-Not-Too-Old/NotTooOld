// Free disk space, for Tape 8. Apart from the module: <windows.h> and Rack's headers do not mix well.
// License: GPL-3.0-or-later
#include <string>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

double tape8DiskFree(const std::string& folder) {
	wchar_t w[1024];
	if (!MultiByteToWideChar(CP_UTF8, 0, folder.c_str(), -1, w, 1024))
		return -1.0;
	ULARGE_INTEGER n;
	return GetDiskFreeSpaceExW(w, &n, NULL, NULL) ? (double)n.QuadPart : -1.0;
}
#else
#include <sys/statvfs.h>

double tape8DiskFree(const std::string& folder) {
	struct statvfs s;
	return statvfs(folder.c_str(), &s) == 0 ? (double)s.f_bavail * (double)s.f_frsize : -1.0;
}
#endif
