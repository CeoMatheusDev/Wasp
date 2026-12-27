/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#pragma once

#include <WpEditor/Core/Context.h>
#include <WpEditor/Core/Editor.h>

namespace WpEditor::Core
{
	/**
	* Entry point of WpEditor
	*/
	class Application
	{
	public:
		/**
		* Constructor
		* @param p_projectFolder (The folder containing the .wpproject file)
		*/
		Application(const std::filesystem::path& p_projectFolder);

		/**
		* Destructor
		*/
		virtual ~Application();

		/**
		* Run the app
		*/
		void Run();

		/**
		* Returns true if the app is running
		*/
		bool IsRunning() const;

	private:
		Context m_context;
		Editor m_editor;
	};
}