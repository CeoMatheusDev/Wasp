/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <WpTools/Utils/PathParser.h>
#include <WpTools/Utils/SystemCalls.h>

#ifdef _WIN32
#include <Windows.h>
#include <ShlObj.h>
#else
#include <climits>
#include <cstdlib>
#include <fcntl.h>
#include <spawn.h>
#include <unistd.h>
#include <pwd.h>
#include <sys/types.h>
#include <sys/wait.h>
#endif

#include <cassert>
#include <cstring>
#include <format>
#include <memory>
#include <vector>

#ifndef _WIN32
namespace
{
	// Child-process helpers. Programs are always started with an argv vector
	// through execvp(), never through a shell, so file paths and user text
	// are passed verbatim and cannot inject shell syntax.

	void RedirectToDevNull(int p_fd)
	{
		const int devNull = ::open("/dev/null", O_RDWR);
		if (devNull >= 0)
		{
			::dup2(devNull, p_fd);
			if (devNull > STDERR_FILENO)
				::close(devNull);
		}
	}

	// Runs a program synchronously. When p_capturedStdout is not null, the
	// child's stdout is piped back into it; stderr is always discarded.
	// Returns the exit code, or -1 when the process could not be started.
	int RunProcess(const std::string& p_program, const std::vector<std::string>& p_args,
		const std::string& p_workingDir, std::string* p_capturedStdout)
	{
		int pipeFds[2] = { -1, -1 };
		if (p_capturedStdout != nullptr && ::pipe(pipeFds) != 0)
			return -1;

		const pid_t pid = ::fork();
		if (pid < 0)
		{
			if (pipeFds[0] >= 0)
			{
				::close(pipeFds[0]);
				::close(pipeFds[1]);
			}
			return -1;
		}

		if (pid == 0)
		{
			if (!p_workingDir.empty())
				::chdir(p_workingDir.c_str());

			RedirectToDevNull(STDIN_FILENO);
			RedirectToDevNull(STDERR_FILENO);
			if (p_capturedStdout != nullptr)
			{
				::close(pipeFds[0]);
				::dup2(pipeFds[1], STDOUT_FILENO);
				::close(pipeFds[1]);
			}

			std::vector<std::string> storage;
			storage.reserve(p_args.size() + 1);
			storage.push_back(p_program);
			storage.insert(storage.end(), p_args.begin(), p_args.end());

			std::vector<char*> argv;
			argv.reserve(storage.size() + 1);
			for (auto& arg : storage)
				argv.push_back(arg.data());
			argv.push_back(nullptr);

			::execvp(p_program.c_str(), argv.data());
			::_exit(127);
		}

		if (p_capturedStdout != nullptr)
		{
			::close(pipeFds[1]);
			char buffer[4096];
			ssize_t count = 0;
			while ((count = ::read(pipeFds[0], buffer, sizeof(buffer))) > 0)
				p_capturedStdout->append(buffer, static_cast<size_t>(count));
			::close(pipeFds[0]);
		}

		int status = 0;
		if (::waitpid(pid, &status, 0) < 0)
			return -1;
		return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
	}

	// Starts a program detached from the caller using a double fork, so the
	// grandchild is reparented to init and never becomes a zombie.
	bool SpawnDetachedProcess(const std::string& p_program, const std::vector<std::string>& p_args,
		const std::string& p_workingDir)
	{
		const pid_t pid = ::fork();
		if (pid < 0)
			return false;

		if (pid > 0)
		{
			int status = 0;
			::waitpid(pid, &status, 0);
			return true;
		}

		if (::fork() > 0)
			::_exit(0);

		::setsid();
		if (!p_workingDir.empty())
			::chdir(p_workingDir.c_str());
		RedirectToDevNull(STDIN_FILENO);
		RedirectToDevNull(STDOUT_FILENO);
		RedirectToDevNull(STDERR_FILENO);

		std::vector<std::string> storage;
		storage.reserve(p_args.size() + 1);
		storage.push_back(p_program);
		storage.insert(storage.end(), p_args.begin(), p_args.end());

		std::vector<char*> argv;
		argv.reserve(storage.size() + 1);
		for (auto& arg : storage)
			argv.push_back(arg.data());
		argv.push_back(nullptr);

		::execvp(p_program.c_str(), argv.data());
		::_exit(127);
	}
}
#endif

void WpTools::Utils::SystemCalls::ShowInExplorer(const std::string & p_path)
{
#ifdef _WIN32
	ShellExecuteA(NULL, "open", WpTools::Utils::PathParser::MakeWindowsStyle(p_path).c_str(), NULL, NULL, SW_SHOWNORMAL);
#else
	SpawnDetached("xdg-open", { p_path });
#endif
}

void WpTools::Utils::SystemCalls::OpenFile(const std::string & p_file, const std::string & p_workingDir)
{
#ifdef _WIN32
	ShellExecuteA(NULL, "open", WpTools::Utils::PathParser::MakeWindowsStyle(p_file).c_str(), NULL,
		p_workingDir.empty() ? NULL : WpTools::Utils::PathParser::MakeWindowsStyle(p_workingDir).c_str(),
		SW_SHOWNORMAL);
#else
	SpawnDetached("xdg-open", { p_file }, p_workingDir);
#endif
}

void WpTools::Utils::SystemCalls::RunProgram(const std::string& p_file, const std::string& p_workingDir)
{
#ifdef _WIN32
	OpenFile(p_file, p_workingDir);
#else
	SpawnDetached(p_file, {}, p_workingDir);
#endif
}

bool WpTools::Utils::SystemCalls::SetExecutableIcon(
	[[maybe_unused]] const std::filesystem::path& p_executablePath,
	[[maybe_unused]] const std::span<const uint8_t> p_iconData,
	[[maybe_unused]] const uint32_t p_iconWidth,
	[[maybe_unused]] const uint32_t p_iconHeight
)
{
#if defined(_WIN32)
	constexpr WORD kGroupResourceId = 101;
	constexpr WORD kImageResourceId = 65000;
	constexpr UINT kMaxIconSize = 256;
	constexpr WORD kLanguageIds[] = {
		MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US),
		MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_CAN),
		MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL)
	};
#pragma pack(push, 1)
	struct GroupIconResource
	{
		WORD reserved = 0;
		WORD type = 1;
		WORD count = 1;
		BYTE width = 0;
		BYTE height = 0;
		BYTE colorCount = 0;
		BYTE reserved2 = 0;
		WORD planes = 1;
		WORD bitCount = 32;
		DWORD bytesInRes = 0;
		WORD resourceId = kImageResourceId;
	};
#pragma pack(pop)
	static_assert(sizeof(GroupIconResource) == 20u);

	if (p_iconWidth == 0u || p_iconHeight == 0u || p_iconData.empty())
	{
		return false;
	}

	const size_t requiredBytes = static_cast<size_t>(p_iconWidth) * static_cast<size_t>(p_iconHeight) * 4u;
	if (p_iconData.size() < requiredBytes)
	{
		return false;
	}

	const UINT iconWidth = p_iconWidth > kMaxIconSize ? kMaxIconSize : p_iconWidth;
	const UINT iconHeight = p_iconHeight > kMaxIconSize ? kMaxIconSize : p_iconHeight;
	if (iconWidth == 0u || iconHeight == 0u)
	{
		return false;
	}

	const size_t rowBytes = static_cast<size_t>(iconWidth) * 4u;
	std::vector<BYTE> xorBitmapData(rowBytes * static_cast<size_t>(iconHeight));

	// WpRendering::Data::Image loads pixels in bottom-up order, which matches ICO DIB expectations.
	for (UINT y = 0u; y < iconHeight; ++y)
	{
		const UINT sourceY = static_cast<UINT>((static_cast<uint64_t>(y) * p_iconHeight) / iconHeight);
		const size_t dstOffset = static_cast<size_t>(y) * rowBytes;

		for (UINT x = 0u; x < iconWidth; ++x)
		{
			const UINT sourceX = static_cast<UINT>((static_cast<uint64_t>(x) * p_iconWidth) / iconWidth);
			const size_t sourceOffset = (static_cast<size_t>(sourceY) * p_iconWidth + sourceX) * 4u;
			const size_t dstPixelOffset = dstOffset + static_cast<size_t>(x) * 4u;

			xorBitmapData[dstPixelOffset + 0u] = p_iconData[sourceOffset + 2u];
			xorBitmapData[dstPixelOffset + 1u] = p_iconData[sourceOffset + 1u];
			xorBitmapData[dstPixelOffset + 2u] = p_iconData[sourceOffset + 0u];
			xorBitmapData[dstPixelOffset + 3u] = p_iconData[sourceOffset + 3u];
		}
	}

	const size_t andMaskRowBytes = static_cast<size_t>((iconWidth + 31u) / 32u) * 4u;
	std::vector<BYTE> andMaskData(andMaskRowBytes * static_cast<size_t>(iconHeight), 0u);
	BITMAPINFOHEADER iconHeader{};
	iconHeader.biSize = sizeof(BITMAPINFOHEADER);
	iconHeader.biWidth = static_cast<LONG>(iconWidth);
	iconHeader.biHeight = static_cast<LONG>(iconHeight * 2u);
	iconHeader.biPlanes = 1;
	iconHeader.biBitCount = 32;
	iconHeader.biCompression = BI_RGB;
	iconHeader.biSizeImage = static_cast<DWORD>(xorBitmapData.size());

	std::vector<BYTE> iconResourceData(sizeof(BITMAPINFOHEADER) + xorBitmapData.size() + andMaskData.size());
	std::memcpy(iconResourceData.data(), &iconHeader, sizeof(BITMAPINFOHEADER));
	std::memcpy(iconResourceData.data() + sizeof(BITMAPINFOHEADER), xorBitmapData.data(), xorBitmapData.size());
	std::memcpy(iconResourceData.data() + sizeof(BITMAPINFOHEADER) + xorBitmapData.size(), andMaskData.data(), andMaskData.size());

	GroupIconResource groupResourceData{};
	groupResourceData.width = iconWidth >= kMaxIconSize ? 0u : static_cast<BYTE>(iconWidth);
	groupResourceData.height = iconHeight >= kMaxIconSize ? 0u : static_cast<BYTE>(iconHeight);
	groupResourceData.bytesInRes = static_cast<DWORD>(iconResourceData.size());

	const std::wstring executablePath = p_executablePath.wstring();
	HANDLE updateHandle = BeginUpdateResourceW(executablePath.c_str(), FALSE);
	if (!updateHandle)
	{
		return false;
	}

	bool updated = false;
	for (const WORD languageId : kLanguageIds)
	{
		const bool iconUpdated = UpdateResourceW(
			updateHandle,
			MAKEINTRESOURCEW(3),
			MAKEINTRESOURCEW(kImageResourceId),
			languageId,
			iconResourceData.data(),
			static_cast<DWORD>(iconResourceData.size())
		) != FALSE;
		const bool groupUpdated = UpdateResourceW(
			updateHandle,
			MAKEINTRESOURCEW(14),
			MAKEINTRESOURCEW(kGroupResourceId),
			languageId,
			&groupResourceData,
			static_cast<DWORD>(sizeof(groupResourceData))
		) != FALSE;

		if (iconUpdated && groupUpdated)
		{
			updated = true;
		}
	}

	if (!updated)
	{
		EndUpdateResourceW(updateHandle, TRUE);
		return false;
	}

	return EndUpdateResourceW(updateHandle, FALSE) != FALSE;
#else
	return false;
#endif
}

void WpTools::Utils::SystemCalls::EditFile(const std::string & p_file)
{
#ifdef _WIN32
	ShellExecuteW(NULL, NULL, std::wstring(p_file.begin(), p_file.end()).c_str(), NULL, NULL, SW_NORMAL);
#else
	SpawnDetached("xdg-open", { p_file });
#endif
}

void WpTools::Utils::SystemCalls::OpenURL(const std::string& p_url)
{
#ifdef _WIN32
	ShellExecute(0, 0, p_url.c_str(), 0, 0, SW_SHOW);
#else
	SpawnDetached("xdg-open", { p_url });
#endif
}

std::string WpTools::Utils::SystemCalls::GetPathToAppdata()
{
#ifdef _WIN32
	// Retrieve app-data path
	PWSTR rawPath = nullptr;
	const HRESULT hr = SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &rawPath);
	std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> path(rawPath, CoTaskMemFree);
	assert(SUCCEEDED(hr) && "Failed to get AppData path");

	// Convert app-data path from wide char to UTF-8 string
	const int size_needed = WideCharToMultiByte(CP_UTF8, 0, path.get(), -1, nullptr, 0, nullptr, nullptr);
	assert(size_needed > 0 && "failed to convert from wide char to UTF-8");
	std::string appDataPath(size_needed - 1, 0);
	WideCharToMultiByte(CP_UTF8, 0, path.get(), -1, &appDataPath[0], size_needed, nullptr, nullptr);
	return appDataPath;
#else
	// On Linux, use the home directory or XDG_CONFIG_HOME
	const char* configHome = std::getenv("XDG_CONFIG_HOME");
	if (configHome != nullptr && configHome[0] != '\0')
	{
		return std::string(configHome);
	}

	const char* home = std::getenv("HOME");
	if (home != nullptr && home[0] != '\0')
	{
		return std::string(home) + "/.config";
	}

	// Fallback to pwd if HOME is not set
	struct passwd* pw = getpwuid(getuid());
	assert(pw != nullptr && "Failed to get user home directory");
	return std::string(pw->pw_dir) + "/.config";
#endif
}

std::filesystem::path WpTools::Utils::SystemCalls::GetExecutablePath()
{
#ifdef _WIN32
	std::wstring buffer(MAX_PATH, L'\0');

	while (true)
	{
		const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
		if (length == 0)
			return {};

		// Truncated: the buffer was too small, grow it and retry
		if (length >= buffer.size())
		{
			buffer.resize(buffer.size() * 2);
			continue;
		}

		buffer.resize(length);
		return std::filesystem::path(buffer);
	}
#elif defined(__linux__)
	char buffer[PATH_MAX] = {};
	const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
	if (length <= 0)
		return {};

	return std::filesystem::path(std::string(buffer, static_cast<size_t>(length)));
#else
	return {};
#endif
}

bool WpTools::Utils::SystemCalls::CommandExists(const std::string& p_program)
{
	if (p_program.empty())
		return false;

#ifdef _WIN32
	const bool hasPathSeparator = p_program.find_first_of("/\\") != std::string::npos;
	if (hasPathSeparator)
	{
		const DWORD attributes = GetFileAttributesA(p_program.c_str());
		return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	char buffer[MAX_PATH] = {};
	return SearchPathA(nullptr, p_program.c_str(), ".exe", MAX_PATH, buffer, nullptr) > 0;
#else
	if (p_program.find('/') != std::string::npos)
		return ::access(p_program.c_str(), X_OK) == 0;

	const char* pathEnv = std::getenv("PATH");
	if (pathEnv == nullptr)
		return false;

	const std::string path{ pathEnv };
	size_t start = 0;
	while (start <= path.size())
	{
		const size_t separator = path.find(':', start);
		std::string entry = path.substr(start, separator == std::string::npos ? std::string::npos : separator - start);
		if (entry.empty())
			entry = ".";
		if (::access((entry + "/" + p_program).c_str(), X_OK) == 0)
			return true;
		if (separator == std::string::npos)
			break;
		start = separator + 1;
	}
	return false;
#endif
}

int WpTools::Utils::SystemCalls::RunAndWait(const std::string& p_program, const std::vector<std::string>& p_args)
{
#ifdef _WIN32
	return ExecuteProgram(p_program, p_args) ? 0 : -1;
#else
	return RunProcess(p_program, p_args, "", nullptr);
#endif
}

int WpTools::Utils::SystemCalls::RunAndCapture(const std::string& p_program, const std::vector<std::string>& p_args, std::string& p_stdout)
{
	p_stdout.clear();

#ifdef _WIN32
	// Redirect the child's output to a temporary file: simple and safe for
	// the small outputs this API is used for (dialogs and similar tools).
	const std::filesystem::path tempFile = std::filesystem::temp_directory_path() /
		std::format("wasp_capture_{}.tmp", static_cast<unsigned long>(GetCurrentProcessId()));

	HANDLE fileHandle = CreateFileA(tempFile.string().c_str(), GENERIC_WRITE, FILE_SHARE_READ,
		nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
	if (fileHandle == INVALID_HANDLE_VALUE)
		return -1;

	STARTUPINFOA startupInfo{};
	startupInfo.cb = sizeof(startupInfo);
	startupInfo.dwFlags = STARTF_USESTDHANDLES;
	startupInfo.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
	startupInfo.hStdOutput = fileHandle;
	startupInfo.hStdError = fileHandle;

	std::string commandLine = "\"" + p_program + "\"";
	for (const auto& arg : p_args)
		commandLine += " \"" + arg + "\"";

	PROCESS_INFORMATION processInfo{};
	const bool created = CreateProcessA(nullptr, commandLine.data(), nullptr, nullptr, TRUE,
		CREATE_NO_WINDOW, nullptr, nullptr, &startupInfo, &processInfo);
	CloseHandle(fileHandle);
	if (!created)
		return -1;

	WaitForSingleObject(processInfo.hProcess, INFINITE);
	DWORD exitCode = 0;
	GetExitCodeProcess(processInfo.hProcess, &exitCode);
	CloseHandle(processInfo.hProcess);
	CloseHandle(processInfo.hThread);

	std::error_code errorCode;
	if (std::filesystem::exists(tempFile))
	{
		if (auto stream = std::fopen(tempFile.string().c_str(), "rb"))
		{
			char buffer[4096];
			size_t count = 0;
			while ((count = std::fread(buffer, 1, sizeof(buffer), stream)) > 0)
				p_stdout.append(buffer, count);
			std::fclose(stream);
		}
	}
	std::filesystem::remove(tempFile, errorCode);
	return static_cast<int>(exitCode);
#else
	return RunProcess(p_program, p_args, "", &p_stdout);
#endif
}

bool WpTools::Utils::SystemCalls::ExecuteProgram(const std::string& p_program, const std::vector<std::string>& p_args, const std::string& p_workingDir)
{
#ifdef _WIN32
	std::string commandLine = "\"" + p_program + "\"";
	for (const auto& arg : p_args)
		commandLine += " \"" + arg + "\"";

	STARTUPINFOA startupInfo{};
	startupInfo.cb = sizeof(startupInfo);
	PROCESS_INFORMATION processInfo{};
	const bool created = CreateProcessA(nullptr, commandLine.data(), nullptr, nullptr, FALSE,
		CREATE_NO_WINDOW, nullptr, p_workingDir.empty() ? nullptr : p_workingDir.c_str(),
		&startupInfo, &processInfo);
	if (!created)
		return false;

	WaitForSingleObject(processInfo.hProcess, INFINITE);
	DWORD exitCode = 0;
	GetExitCodeProcess(processInfo.hProcess, &exitCode);
	CloseHandle(processInfo.hProcess);
	CloseHandle(processInfo.hThread);
	return exitCode == 0;
#else
	return RunProcess(p_program, p_args, p_workingDir, nullptr) == 0;
#endif
}

void WpTools::Utils::SystemCalls::SpawnDetached(const std::string& p_program, const std::vector<std::string>& p_args, const std::string& p_workingDir)
{
#ifdef _WIN32
	std::string commandLine = "\"" + p_program + "\"";
	for (const auto& arg : p_args)
		commandLine += " \"" + arg + "\"";

	STARTUPINFOA startupInfo{};
	startupInfo.cb = sizeof(startupInfo);
	PROCESS_INFORMATION processInfo{};
	if (CreateProcessA(nullptr, commandLine.data(), nullptr, nullptr, FALSE,
		DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr,
		p_workingDir.empty() ? nullptr : p_workingDir.c_str(), &startupInfo, &processInfo))
	{
		CloseHandle(processInfo.hProcess);
		CloseHandle(processInfo.hThread);
	}
#else
	SpawnDetachedProcess(p_program, p_args, p_workingDir);
#endif
}

bool WpTools::Utils::SystemCalls::ExecuteCommand(const std::string_view p_command)
{
#if defined(_WIN32)
	STARTUPINFO startupInfo;
	PROCESS_INFORMATION processInfo;

	ZeroMemory(&startupInfo, sizeof(startupInfo));
	startupInfo.cb = sizeof(startupInfo);
	ZeroMemory(&processInfo, sizeof(processInfo));

	std::string command = std::format("cmd.exe /c {}", p_command);

	bool success = CreateProcess(
		nullptr,			// Application name (nullptr uses command line)
		command.data(),			// Command to execute
		nullptr,			// Process security attributes
		nullptr,			// Thread security attributes
		FALSE,				// Do not inherit handles
		CREATE_NO_WINDOW,		// Run the process without a window
		nullptr,			// Environment variables
		nullptr,			// Current directory
		&startupInfo,			// STARTUPINFO structure
		&processInfo			// PROCESS_INFORMATION structure
	);

	if (!success)
		return false;

	// Wait until child process exits
	WaitForSingleObject(processInfo.hProcess, INFINITE);

	// Check the exit code of the child process
	DWORD exitCode = 0;
	GetExitCodeProcess(processInfo.hProcess, &exitCode);

	// Close the process and thread handles
	CloseHandle(processInfo.hProcess);
	CloseHandle(processInfo.hThread);

	return exitCode == 0;
#else
	// Legacy trusted-command path (see the header note): the string is run
	// synchronously through /bin/sh so the real exit code can be reported.
	// Unlike the previous implementation, the command is NOT detached with
	// " &", which made std::system() report success almost unconditionally.
	const std::string command{ p_command };
	char* const argv[] = {
		const_cast<char*>("sh"),
		const_cast<char*>("-c"),
		const_cast<char*>(command.c_str()),
		nullptr
	};

	pid_t pid = 0;
	if (::posix_spawn(&pid, "/bin/sh", nullptr, nullptr, argv, ::environ) != 0)
		return false;

	int status = 0;
	if (::waitpid(pid, &status, 0) < 0)
		return false;
	return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}
