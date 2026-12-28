/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdio>
#include <memory>
#include <array>
#endif

#include "WpWindowing/Dialogs/MessageBox.h"

#include <WpTools/Utils/SystemCalls.h>

#undef MessageBox

WpWindowing::Dialogs::MessageBox::MessageBox(std::string p_title, std::string p_message, EMessageType p_messageType, EButtonLayout p_buttonLayout, bool p_autoSpawn) :
	m_title(p_title),
	m_message(p_message),
	m_buttonLayout(p_buttonLayout),
	m_messageType(p_messageType)
{
	if (p_autoSpawn)
		Spawn();
}

const WpWindowing::Dialogs::MessageBox::EUserAction& WpWindowing::Dialogs::MessageBox::GetUserAction() const
{
	return m_userResult;
}

void WpWindowing::Dialogs::MessageBox::Spawn()
{
#ifdef _WIN32
	int msgboxID = MessageBoxA
	(
		nullptr,
		static_cast<LPCSTR>(m_message.c_str()),
		static_cast<LPCSTR>(m_title.c_str()),
		static_cast<UINT>(m_messageType) | static_cast<UINT>(m_buttonLayout) | MB_DEFBUTTON2
	);

	m_userResult = static_cast<EUserAction>(msgboxID);
#else
	// Linux implementation using zenity
	// @note The dialog is no longer attached to the application window: the
	// previous GLFW-based implementation used the native X11 window id for
	// zenity's --attach option, which SDL3 does not expose portably.

	// For single-button (OK only) layouts, use the typed dialog (--info/--warning/--error).
	// These don't support extra button labels but always show a single OK button.
	// For multi-button layouts, use --question which supports ok-label/cancel-label.
	const bool singleButton =
		m_buttonLayout == EButtonLayout::OK ||
		m_buttonLayout == EButtonLayout::HELP;

	std::string dialogType;
	if (singleButton)
	{
		switch (m_messageType)
		{
			case EMessageType::ERROR:       dialogType = "--error";    break;
			case EMessageType::WARNING:     dialogType = "--warning";  break;
			case EMessageType::INFORMATION: dialogType = "--info";     break;
			default:                        dialogType = "--info";     break;
		}
	}
	else
	{
		dialogType = "--question";
	}

	// Arguments are passed as an argv vector (no shell), so the title and
	// message are taken verbatim and cannot inject shell syntax.
	std::vector<std::string> arguments = {
		dialogType,
		"--title=" + m_title,
		"--text=" + m_message,
		"--no-markup"
	};

	bool useExtraButtons = false;

	if (!singleButton)
	{
		switch (m_buttonLayout)
		{
			case EButtonLayout::OK_CANCEL:
				arguments.push_back("--ok-label=OK");
				arguments.push_back("--cancel-label=Cancel");
				break;
			case EButtonLayout::YES_NO:
				arguments.push_back("--ok-label=Yes");
				arguments.push_back("--cancel-label=No");
				break;
			case EButtonLayout::YES_NO_CANCEL:
				useExtraButtons = true;
				arguments.push_back("--extra-button=Yes");
				arguments.push_back("--extra-button=No");
				arguments.push_back("--extra-button=Cancel");
				break;
			case EButtonLayout::RETRY_CANCEL:
				arguments.push_back("--ok-label=Retry");
				arguments.push_back("--cancel-label=Cancel");
				break;
			case EButtonLayout::ABORT_RETRY_IGNORE:
				useExtraButtons = true;
				arguments.push_back("--extra-button=Abort");
				arguments.push_back("--extra-button=Retry");
				arguments.push_back("--extra-button=Ignore");
				break;
			case EButtonLayout::CANCEL_TRYAGAIN_CONTINUE:
				useExtraButtons = true;
				arguments.push_back("--extra-button=Cancel");
				arguments.push_back("--extra-button=Try Again");
				arguments.push_back("--extra-button=Continue");
				break;
			default:
				break;
		}
	}

	// Run the dialog exactly once. Extra-button layouts print the pressed
	// button's label on stdout; the others report through the exit code
	// (zenity: 0 = OK/Yes/Retry, 1 = Cancel/No, -1 = error).
	std::string output;
	const int zenityResult = useExtraButtons
		? WpTools::Utils::SystemCalls::RunAndCapture("zenity", arguments, output)
		: WpTools::Utils::SystemCalls::RunAndWait("zenity", arguments);

	if (!output.empty() && output.back() == '\n')
		output.pop_back();

	if (useExtraButtons)
	{
		// Map based on button text and layout
		if (m_buttonLayout == EButtonLayout::YES_NO_CANCEL)
		{
			if (output == "Yes")
				m_userResult = EUserAction::YES;
			else if (output == "No")
				m_userResult = EUserAction::NO;
			else
				m_userResult = EUserAction::CANCEL;
		}
		else if (m_buttonLayout == EButtonLayout::ABORT_RETRY_IGNORE)
		{
			if (output == "Abort")
				m_userResult = EUserAction::CANCEL; // Map Abort to Cancel (no direct equivalent)
			else if (output == "Retry")
				m_userResult = EUserAction::RETRY;
			else if (output == "Ignore")
				m_userResult = EUserAction::IGNORE;
			else
				m_userResult = EUserAction::CANCEL; // Dialog closed
		}
		else if (m_buttonLayout == EButtonLayout::CANCEL_TRYAGAIN_CONTINUE)
		{
			if (output == "Try Again")
				m_userResult = EUserAction::TRYAGAIN;
			else if (output == "Continue")
				m_userResult = EUserAction::CONTINUE;
			else
				m_userResult = EUserAction::CANCEL;
		}
		else
		{
			m_userResult = EUserAction::CANCEL;
		}
	}
	else
	{
		// Simple OK/Cancel mapping
		if (zenityResult == 0)
		{
			// OK/Yes/Retry button pressed
			switch (m_buttonLayout)
			{
				case EButtonLayout::YES_NO:
					m_userResult = EUserAction::YES;
					break;
				case EButtonLayout::RETRY_CANCEL:
					m_userResult = EUserAction::RETRY;
					break;
				default:
					m_userResult = EUserAction::OK;
					break;
			}
		}
		else
		{
			// Cancel/No button pressed
			switch (m_buttonLayout)
			{
				case EButtonLayout::YES_NO:
					m_userResult = EUserAction::NO;
					break;
				default:
					m_userResult = EUserAction::CANCEL;
					break;
			}
		}
	}

#endif
}
