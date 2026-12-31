// Refrased generic Windows installer template (reusable per project).
// Build with defines, e.g.:
//   x86_64-w64-mingw32-gcc -O2 -s -DAPP_NAME=\"Frameboard\" -DAPP_FOLDER=\"Frameboard\" \
//     -DAPP_VERSION=\"1.6.0\" -o FrameboardSetup.exe installer.c -lshell32 -luser32
// Then append payload: python3 pack_payload.py FrameboardSetup.exe <extension.zip|dir>
// Payload format: entries [u32 name_len][name][u64 size][data], footer [u64 payload_size]["RFRSDPK1"]
// Honest limit: Chrome requires manual "Load unpacked" for non-Web-Store extensions.
// This installer extracts files, copies the path, opens chrome://extensions, shows steps.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifndef APP_NAME
#define APP_NAME "Frameboard"
#endif
#ifndef APP_FOLDER
#define APP_FOLDER "Frameboard"
#endif
#ifndef APP_VERSION
#define APP_VERSION "1.6.0"
#endif
#ifndef APP_KIND
#define APP_KIND "extension" /* extension | desktop */
#endif

static int make_dirs(const char *path) {
    char tmp[MAX_PATH]; strncpy(tmp, path, sizeof(tmp)-1); tmp[sizeof(tmp)-1]=0;
    for (char *p = tmp + 3; *p; p++) {
        if (*p == '\\' || *p == '/') { *p = 0; CreateDirectoryA(tmp, NULL); *p = '\\'; }
    }
    CreateDirectoryA(tmp, NULL);
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

static void copy_clipboard(const char *text) {
    if (!OpenClipboard(NULL)) return;
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, strlen(text) + 1);
    if (h) { strcpy((char*)GlobalLock(h), text); GlobalUnlock(h); SetClipboardData(CF_TEXT, h); }
    CloseClipboard();
}

static int extract_payload(const char *dest) {
    char self[MAX_PATH]; GetModuleFileNameA(NULL, self, MAX_PATH);
    FILE *f = fopen(self, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); long total = ftell(f);
    if (total < 16) { fclose(f); return 0; }
    fseek(f, total - 16, SEEK_SET);
    uint64_t payload_size; char magic[9] = {0};
    fread(&payload_size, 8, 1, f); fread(magic, 1, 8, f);
    if (strcmp(magic, "RFRSDPK1") != 0) { fclose(f); return -1; }
    long start = total - 16 - (long)payload_size;
    fseek(f, start, SEEK_SET);
    long pos = start, end = total - 16;
    int count = 0;
    while (pos < end) {
        uint32_t nlen; if (fread(&nlen, 4, 1, f) != 1) break; pos += 4;
        if (nlen == 0 || nlen > 512) break;
        char name[513]; fread(name, 1, nlen, f); name[nlen] = 0; pos += nlen;
        uint64_t size; fread(&size, 8, 1, f); pos += 8;
        // safety: no traversal
        if (strstr(name, "..")) { fseek(f, (long)size, SEEK_CUR); pos += (long)size; continue; }
        char out[MAX_PATH]; snprintf(out, sizeof(out), "%s\\%s", dest, name);
        for (char *p = out; *p; p++) if (*p == '/') *p = '\\';
        char dir[MAX_PATH]; strncpy(dir, out, sizeof(dir)-1); dir[sizeof(dir)-1]=0;
        char *slash = strrchr(dir, '\\'); if (slash) { *slash = 0; make_dirs(dir); }
        FILE *o = fopen(out, "wb"); if (!o) { fclose(f); return 0; }
        char buf[65536]; uint64_t left = size;
        while (left) { size_t chunk = left > sizeof(buf) ? sizeof(buf) : (size_t)left;
            size_t r = fread(buf, 1, chunk, f); if (!r) break; fwrite(buf, 1, r, o); left -= r; }
        fclose(o); pos += (long)size; count++;
    }
    fclose(f); return count;
}

static void open_chrome_extensions(void) {
    const char *candidates[] = {
        "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
        "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe", NULL };
    char local[MAX_PATH]; GetEnvironmentVariableA("LOCALAPPDATA", local, MAX_PATH);
    char user_chrome[MAX_PATH];
    snprintf(user_chrome, sizeof(user_chrome), "%s\\Google\\Chrome\\Application\\chrome.exe", local);
    if (GetFileAttributesA(user_chrome) != INVALID_FILE_ATTRIBUTES) {
        ShellExecuteA(NULL, "open", user_chrome, "chrome://extensions", NULL, SW_SHOW); return;
    }
    for (int i = 0; candidates[i]; i++)
        if (GetFileAttributesA(candidates[i]) != INVALID_FILE_ATTRIBUTES) {
            ShellExecuteA(NULL, "open", candidates[i], "chrome://extensions", NULL, SW_SHOW); return;
        }
    ShellExecuteA(NULL, "open", "chrome", "chrome://extensions", NULL, SW_SHOW);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE hp, LPSTR cmd, int show) {
    (void)hi; (void)hp; (void)cmd; (void)show;
    char local[MAX_PATH]; GetEnvironmentVariableA("LOCALAPPDATA", local, MAX_PATH);
    char dest[MAX_PATH]; snprintf(dest, sizeof(dest), "%s\\%s", local, APP_FOLDER);
    make_dirs(dest);
    int n = extract_payload(dest);
    if (n <= 0) {
        MessageBoxA(NULL, "Setup payload missing or extraction failed.\nDownload again from refrased.dev",
                    APP_NAME " Setup", MB_ICONERROR | MB_OK);
        return 1;
    }
    char guide[MAX_PATH]; snprintf(guide, sizeof(guide), "%s\\INSTALL.txt", dest);
    FILE *g = fopen(guide, "w");
    if (g) {
        fprintf(g, "%s v%s installed to:\n%s\n\n", APP_NAME, APP_VERSION, dest);
        if (strcmp(APP_KIND, "extension") == 0)
            fprintf(g, "Finish in Chrome (30 seconds, one time):\n"
                       "1. Open chrome://extensions\n"
                       "2. Turn ON Developer mode (top right)\n"
                       "3. Click Load unpacked, paste this folder path (already on your clipboard):\n%s\n\n"
                       "Chrome requires this manual step for extensions outside the Web Store.\n"
                       "Do not delete this folder - Chrome loads the extension from here.\n"
                       "Uninstall: remove it in chrome://extensions, then delete this folder.\n", dest);
        fclose(g);
    }
    copy_clipboard(dest);
    char msg[2048];
    if (strcmp(APP_KIND, "extension") == 0) {
        snprintf(msg, sizeof(msg),
            "%s v%s extracted to:\n%s\n\n"
            "Chrome needs one manual step (extensions outside the Web Store):\n\n"
            "1. Chrome extensions page is opening now\n"
            "2. Turn ON Developer mode (top right)\n"
            "3. Click Load unpacked -> paste path (copied to clipboard) -> Enter\n\n"
            "Don't delete the folder - Chrome loads from there.", APP_NAME, APP_VERSION, dest);
        MessageBoxA(NULL, msg, APP_NAME " Setup", MB_ICONINFORMATION | MB_OK);
        open_chrome_extensions();
    } else {
        char app[MAX_PATH]; snprintf(app, sizeof(app), "%s\\index.html", dest);
        snprintf(msg, sizeof(msg), "%s v%s installed to:\n%s\n\nOpening now - it works offline.\nTip: bookmark it, or re-run this setup anytime.", APP_NAME, APP_VERSION, dest);
        MessageBoxA(NULL, msg, APP_NAME " Setup", MB_ICONINFORMATION | MB_OK);
        ShellExecuteA(NULL, "open", app, NULL, NULL, SW_SHOW);
    }
    return 0;
}
