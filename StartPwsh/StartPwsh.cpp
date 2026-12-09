//
// StartPwsh.cpp
// Main application file
// Open Source under MIT License
//
// Icon file is copyright by Microsoft
//

#define VC_EXTRALEAN
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cwctype>
#include <string>

bool g_cmdFallback = false;
bool g_quiet = false;

void CmdLineSplitter(wchar_t *& cmdLine, wchar_t *& toolCmdLineArgs);
bool ParseToolCmdLineArgs(const wchar_t* args);

int __stdcall wWinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPWSTR lpCmdLine,
	_In_ int nShowCmd
)
{
	wchar_t *toolCmdLineArgs = nullptr;
	CmdLineSplitter(lpCmdLine, toolCmdLineArgs);

	if (toolCmdLineArgs != nullptr)
	{
		const bool parseSucc = ParseToolCmdLineArgs(toolCmdLineArgs);
		if (!parseSucc && !g_quiet)
		{
			MessageBoxW(NULL, L"Failed to parse tool command line arguments", L"StartPwsh", MB_ICONERROR | MB_OK);
			return 1;
		}
	}

	std::wstring cmdLine;
	cmdLine = L"pwsh.exe";

	if (lpCmdLine != nullptr && lpCmdLine[0] != 0)
	{
		cmdLine += L" ";
		cmdLine += lpCmdLine;
	}

	STARTUPINFOW si;
	PROCESS_INFORMATION pi;

	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	ZeroMemory(&pi, sizeof(pi));

	BOOL succ = CreateProcessW(
		NULL, // app; use NULL and specify app as first arg in `cmdline` to trigger search behavior
		const_cast<wchar_t*>(cmdLine.c_str()), // cmdline
		NULL, // procAttr
		NULL, // threadAttr
		FALSE, // inheritHandles
		0, // creationFlags
		NULL, // env
		NULL, // curDir
		&si, // startupInfo
		&pi); // processInfo

	if (!succ && g_cmdFallback)
	{
		// failed to start powershell
		cmdLine = L"cmd.exe";

		if (lpCmdLine != nullptr && lpCmdLine[0] != 0)
		{
			cmdLine += L" ";
			cmdLine += lpCmdLine;
		}

		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		ZeroMemory(&pi, sizeof(pi));

		succ = CreateProcessW(
			NULL, // app; use NULL and specify app as first arg in `cmdline` to trigger search behavior
			const_cast<wchar_t*>(cmdLine.c_str()), // cmdline
			NULL, // procAttr
			NULL, // threadAttr
			FALSE, // inheritHandles
			0, // creationFlags
			NULL, // env
			NULL, // curDir
			&si, // startupInfo
			&pi); // processInfo
	}

	if (!succ && !g_quiet)
	{
		MessageBoxW(
			NULL,
			g_cmdFallback
			? L"Failed to start powershell or cmd fallback"
			: L"Failed to start powershell",
			L"StartPwsh",
			MB_ICONERROR | MB_OK);
	}

	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);

	return succ;
}

void CmdLineSplitter(wchar_t*& cmdLine, wchar_t*& toolCmdLineArgs)
{
	// split at the first occurrance of "\s*(--)\s*" or "\s*\"--\"\s*"
	// everything before is `toolCmdLineArgs`
	// everything after remails `cmdLine`

	for (wchar_t* c = cmdLine; *c != L'\0'; ++c)
	{
		// since c[0] != '\0' because of the loop condition and the string is zero-terminated, accessing c[1] is safe
		if (c[0] == L'-' && c[1] == L'-')
		{
			// since c[1] != '\0' it is now safe to access c[2]

			if (c == cmdLine && (c[2] == L'\0' || std::iswspace(c[2])))
			{
				// separator matched at the beginning of cmdline

				toolCmdLineArgs = nullptr;

				cmdLine = c + 2;
				while (*cmdLine != L'\0' && std::iswspace(*cmdLine)) ++cmdLine;
				return;
			}

			// since c != cmdLine it is now safe to access c[-1]
			if (std::iswspace(c[-1]) && (c[2] == L'\0' || std::iswspace(c[2])))
			{
				// separator matched at c[0]

				toolCmdLineArgs = c - 1;
				while (toolCmdLineArgs >= cmdLine && std::iswspace(*toolCmdLineArgs)) --toolCmdLineArgs;
				toolCmdLineArgs[1] = L'\0';
				toolCmdLineArgs = cmdLine;

				cmdLine = c + 2;
				while (*cmdLine != L'\0' && std::iswspace(*cmdLine)) ++cmdLine;
				return;
			}

			if (c[-1] == L'\"' && (toolCmdLineArgs - 1 == cmdLine || std::iswspace(c[-2]))
				&& c[2] == L'\"' && (c[3] == L'\0' || std::iswspace(c[3])))
			{
				// quoted separator matched at c[-1]

				toolCmdLineArgs = c - 2;
				while (toolCmdLineArgs >= cmdLine && std::iswspace(*toolCmdLineArgs)) --toolCmdLineArgs;
				toolCmdLineArgs[1] = L'\0';
				toolCmdLineArgs = cmdLine;

				cmdLine = c + 3;
				while (*cmdLine != L'\0' && std::iswspace(*cmdLine)) ++cmdLine;
				return;
			}

		}
	}

	// nothing matched. keep as is.
}

bool ParseToolCmdLineArgs(const wchar_t* args)
{
	std::wstring argsStr{ args };
	for(wchar_t& c : argsStr)
	{
		c = std::towlower(c);
	}

	if (argsStr.find(L"-quiet") != std::wstring::npos)
	{
		g_quiet = true;
	}

	if (argsStr.find(L"-cmd-fallback") != std::wstring::npos)
	{
		g_cmdFallback = true;
	}

	// not implemented
	return true;
}
