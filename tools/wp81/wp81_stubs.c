/* Win32 functions the static Visual C++ 2017 runtime refers to that a Windows Phone 8.1 app has
 * no use for.  The phone's
 * loader refuses an executable that names a function it does not export, so these are defined
 * here and never reach the import table.  Each one fails the way its documentation allows, which
 * is a path the runtime already handles (a GUI process has no console either).
 */
#define WIN32_LEAN_AND_MEAN
typedef void *PTR;
typedef unsigned long DWORD;
typedef int BOOL;

/* Callers reach a function either directly or through its __imp_ pointer. */
#define STUB(name, result)                                                                       \
    PTR name(PTR a, PTR b, PTR c, PTR d) {                                                        \
        (void)a; (void)b; (void)c; (void)d;                                                       \
        return (PTR)(result);                                                                     \
    }                                                                                             \
    PTR (*__imp_##name)(PTR, PTR, PTR, PTR) = name;

/* Consoles. printf writes to an invalid handle and the text is dropped. */
STUB(GetStdHandle, 0)
STUB(SetStdHandle, 0)
STUB(GetConsoleCP, 0)
STUB(GetConsoleMode, 0)
STUB(ReadConsoleW, 0)
STUB(WriteConsoleW, 0)
STUB(SetConsoleCtrlHandler, 0)
STUB(MessageBoxA, 0)

/* Libraries by bare name: SDL only asks for optional desktop ones. */
STUB(LoadLibraryA, 0)
STUB(LoadLibraryW, 0)
STUB(LoadPackagedLibrary, 0)

/* Windows 8.1 has this one, but nothing needs more than the ordinary clock. */
void __stdcall GetSystemTimeAsFileTime(PTR time);
void GetSystemTimePreciseAsFileTime(PTR time) { GetSystemTimeAsFileTime(time); }
void (*__imp_GetSystemTimePreciseAsFileTime)(PTR) = GetSystemTimePreciseAsFileTime;

/* The WinRT runtime's last words on an unhandled exception.  Ending the process is all they do. */
__declspec(noreturn) void __fastfail(unsigned int code);
long RoReportUnhandledError(PTR info) { (void)info; return 0; }
void RoFailFastWithErrorContext(long error) { (void)error; __fastfail(7); }
