#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbghelp.h>
#include <wchar.h>
#include <stdio.h>

// Runs outside Unity and only accepts a MoonSweepers.exe beside this helper.
// One small diagnostic dump, not a full heap dump. No network access or recovery.
int wmain(int argc,wchar_t **argv){
 if(argc!=2)return 2;
 wchar_t *end=NULL;unsigned long pid=wcstoul(argv[1],&end,10);
 if(!pid||!end||*end)return 3;
 wchar_t exe[32768],target[32768],dir[32768],path[32768];
 DWORD n=GetModuleFileNameW(NULL,exe,32768);if(!n||n>=32768)return 4;
 wchar_t *slash=wcsrchr(exe,L'\\');if(!slash)return 4;slash[1]=0;
 if(wcslen(exe)+17>=32768)return 4;wcscat(exe,L"MoonSweepers.exe");
 HANDLE process=OpenProcess(PROCESS_QUERY_INFORMATION|PROCESS_VM_READ,FALSE,(DWORD)pid);
 if(!process)return 5;
 n=32768;
 if(!QueryFullProcessImageNameW(process,0,target,&n)||_wcsicmp(exe,target)){CloseHandle(process);return 6;}
 n=GetEnvironmentVariableW(L"LOCALAPPDATA",dir,32768);
 if(!n||n>32000){CloseHandle(process);return 7;}
 wcscat(dir,L"\\MoonAssist");CreateDirectoryW(dir,NULL);
 wcscat(dir,L"\\Diagnostics");CreateDirectoryW(dir,NULL);
 SYSTEMTIME st;GetLocalTime(&st);
 _snwprintf(path,32768,L"%ls\\hang-%lu-%04u%02u%02u-%02u%02u%02u.dmp",dir,pid,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond);
 HANDLE file=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(file==INVALID_HANDLE_VALUE){CloseHandle(process);return 8;}
 BOOL ok=MiniDumpWriteDump(process,(DWORD)pid,file,(MINIDUMP_TYPE)(MiniDumpNormal|MiniDumpWithThreadInfo|MiniDumpWithUnloadedModules),NULL,NULL,NULL);
 DWORD error=ok?0:GetLastError();CloseHandle(file);CloseHandle(process);
 _snwprintf(path,32768,L"%ls\\last-result.txt",dir);
 FILE *log=_wfopen(path,L"w");if(log){fprintf(log,"PID=%lu dump_ok=%d error=%lu\n",pid,(int)ok,(unsigned long)error);fclose(log);}
 return ok?0:9;
}
