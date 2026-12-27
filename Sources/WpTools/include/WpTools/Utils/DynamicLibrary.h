/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <filesystem>
#include <string>

namespace WpTools::Utils
{
	/**
	* Handle a shared library at runtime (DLL on Windows, .so on Linux, .dylib on macOS).
	*
	* The library owns the operating system handle. Opening the same file twice creates two
	* independent handles, it is up to the caller to keep a single owner per plugin.
	*/
	class DynamicLibrary
	{
	public:
		/**
		* Creates a closed library handle
		*/
		DynamicLibrary() = default;

		/**
		* Destructor. Closes the library if it is still open
		*/
		~DynamicLibrary();

		DynamicLibrary(const DynamicLibrary&) = delete;
		DynamicLibrary& operator=(const DynamicLibrary&) = delete;

		/**
		* Move a library handle
		* @param p_other
		*/
		DynamicLibrary(DynamicLibrary&& p_other) noexcept;

		/**
		* Move a library handle (closes the current one first)
		* @param p_other
		*/
		DynamicLibrary& operator=(DynamicLibrary&& p_other) noexcept;

		/**
		* Open a shared library (any already opened library is closed first)
		* @param p_path
		* @note On failure, check GetLastError() for the reason
		* @return True if the library got opened
		*/
		bool Open(const std::filesystem::path& p_path);

		/**
		* Close the library (Does nothing if it is already closed)
		*/
		void Close();

		/**
		* Returns true if a library is currently opened
		*/
		bool IsOpen() const;

		/**
		* Returns the path of the opened library (Empty when closed)
		*/
		const std::filesystem::path& GetPath() const;

		/**
		* Returns the last error message produced by this instance
		*/
		const std::string& GetLastError() const;

		/**
		* Resolve a symbol of the library
		* @param p_name
		* @note On failure, check GetLastError() for the reason
		* @return The symbol address, or nullptr if it cannot be found
		*/
		void* GetSymbol(const std::string& p_name);

		/**
		* Resolve a function symbol of the library
		* @param p_name
		* @note T must be a pointer type (ex: void(*)(int))
		*/
		template<typename T>
		T GetFunction(const std::string& p_name)
		{
			return reinterpret_cast<T>(GetSymbol(p_name));
		}

		/**
		* Returns the platform specific extension of a shared library (".dll", ".so", ".dylib")
		*/
		static const char* GetFileExtension();

		/**
		* Returns the platform specific prefix of a shared library ("" on Windows, "lib" elsewhere)
		*/
		static const char* GetFilePrefix();

	private:
		void* m_handle = nullptr;
		std::filesystem::path m_path;
		std::string m_lastError;
	};
}
