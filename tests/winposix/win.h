#ifdef _WIN32
__declspec(dllimport) int __stdcall MoveFileExA(const char*,const char*,unsigned long);
#define rename(a,b) (MoveFileExA(a,b,1)?0:-1)
#endif
