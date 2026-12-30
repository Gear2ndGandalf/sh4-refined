// v3.111.0 EDITOR E3: what the floating menu's files ask of the in-game editor (editor.inc, which menu.inc includes). Include it right after menu_fwd.h.
// The menu's own files hold their few lines for it between #ifdef EDE_HOOKS .. #endif, so their tests build without it.
#ifndef EDITOR_FWD_H
#define EDITOR_FWD_H
#define EDE_HOOKS
static int g_edeOn;                            // the editor stands in for the menu's window; 0 whenever the menu is closed
static int EdeOffered(void);                   // [Menu] Editor (1; 0 = the row is not there)
static const char *EdeRowWhy(void);            // NULL = it may be opened now, else the row's grey words
static int EdeOpen(void);                      // the row Editor: 1 = open
static void EdeView(void);                     // menulive.inc MfCamRefresh: the free camera's view for this frame
static void EdeEnd(const char *why);           // every way out: bodies and view as before; safe to call at any time
static void EdePoll(const unsigned char *in, unsigned now, int front);  // menu.inc MhPoll
static int EdeFrame(int front);                // menu.inc MhFrameC: 1 = close now
static void EdePlay(void);                     // unit E5 fills it: "Play it"
static void EdeSave(void);                     // the main session fills it: "Save as a pack"
static int EdeTypeMsg(unsigned msg, unsigned wp, long lp);  // v3.114.0 A1: HookProc: 1 = the message was for the name that is typed
#endif
