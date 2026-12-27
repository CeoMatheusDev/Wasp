/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <utility>

#ifdef _WIN32
#	ifndef WIN32_LEAN_AND_MEAN
#		define WIN32_LEAN_AND_MEAN
#	endif
#	ifndef NOMINMAX
#		define NOMINMAX
#	endif
#	include <windows.h>
#else
#	include <dlfcn.h>
#endif

#include <WpTools/Utils/DynamicLibrary.h>

WpTools::Utils::DynamicLibrary::~DynamicLibrary()
{
	Close();
}

WpTools::Utils::DynamicLibrary::DynamicLibrary(DynamicLibrary&& p_other) noexcept :
	m_handle(p_other.m_handle),
	m_path(std::move(p_other.m_path)),
	m_lastError(std::move(p_other.m_lastError))
{
	p_other.m_handle = nullptr;
	p_other.m_path.clear();
}

WpTools::Utils::DynamicLibrary& WpTools::Utils::DynamicLibrary::operator=(DynamicLibrary&& p_other) noexcept
{
	if (this != &p_other)
	{
		Close();

		m_handle = p_other.m_handle;
		m_path = std::move(p_other.m_path);
		m_lastError = std::move(p_other.m_lastError);

		p_other.m_handle = nullptr;
		p_other.m_path.clear();
	}

	return *this;
}

bool WpTools::Utils::DynamicLibrary::Open(const std::filesystem::path& p_path)
{
	Close();
	m_lastError.clear();

	if (p_path.empty())
	{
		m_lastError = "Cannot open a library with an empty path";
		return false;
	}

	std::error_code fileError;
	const bool exists = std::filesystem::exists(p_path, fileError);

	if (fileError || !exists)
	{
		m_lastError = "Library not found: " + p_path.string() + (fileError ? " (" + fileError.message() + ")" : "");
		return false;
	}

#ifdef _WIN32
	void* handle = static_cast<void*>(LoadLibraryExW(p_path.wstring().c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH));

	if (!handle)
	{
		m_lastError = "LoadLibrary failed with error " + std::to_string(GetLastError()) + ": " + p_path.string();
		return false;
	}
#else
	void* handle = dlopen(p_path.string().c_str(), RTLD_NOW | RTLD_LOCAL);

	if (!handle)
	{
		const char* error = dlerror();
		m_lastError = "dlopen failed: " + std::string(error != nullptr ? error : "unknown reason") + " (" + p_path.string() + ")";
		return false;
	}
#endif

	m_handle = handle;
	m_path = p_path;

	return true;
}

void WpTools::Utils::DynamicLibrary::Close()
{
	if (!m_handle)
	{
		return;
	}

#ifdef _WIN32
	FreeLibrary(static_cast<HMODULE>(m_handle));
#else
	dlclose(m_handle);
#endif

	m_handle = nullptr;
	m_path.clear();
}

bool WpTools::Utils::DynamicLibrary::IsOpen() const
{
	return m_handle != nullptr;
}

const std::filesystem::path& WpTools::Utils::DynamicLibrary::GetPath() const
{
	return m_path;
}

const std::string& WpTools::Utils::DynamicLibrary::GetLastError() const
{
	return m_lastError;
}

void* WpTools::Utils::DynamicLibrary::GetSymbol(const std::string& p_name)
{
	if (!m_handle)
	{
		m_lastError = "Cannot resolve \"" + p_name + "\": no library is opened";
		return nullptr;
	}

#ifdef _WIN32
	FARPROC symbol = GetProcAddress(static_cast<HMODULE>(m_handle), p_name.c_str());

	if (!symbol)
	{
		m_lastError = "Symbol \"" + p_name + "\" not found (error " + std::to_string(GetLastError()) + ")";
		return nullptr;
	}

	return reinterpret_cast<void*>(symbol);
#else
	/* dlerror is only meaningful after a call that may have failed: clear the previous state first */
	static_cast<void>(dlerror());

	void* symbol = dlsym(m_handle, p_name.c_str());

	if (!symbol)
	{
		const char* error = dlerror();
		m_lastError = "Symbol \"" + p_name + "\" not found: " + std::string(error != nullptr ? error : "unknown reason");
		return nullptr;
	}

	m_lastError.clear();

	return symbol;
#endif
}

const char* WpTools::Utils::DynamicLibrary::GetFileExtension()
{
#if defined(_WIN32)
	return ".dll";
#elif defined(__APPLE__)
	return ".dylib";
#else
	return ".so";
#endif
}

const char* WpTools::Utils::DynamicLibrary::GetFilePrefix()
{
#if defined(_WIN32)
	return "";
#else
	return "lib";
#endif
}
