/**
* @project: WaspEngine
* @author: WaspEngine Tech.
* @licence: MIT
*/

#include <algorithm>

#include <WpEditor/Core/CommandStack.h>

WpEditor::Core::CommandStack::CommandStack(size_t p_maxDepth) :
	m_maxDepth{ std::max<size_t>(1, p_maxDepth) }
{
}

void WpEditor::Core::CommandStack::Execute(std::unique_ptr<ICommand> p_command)
{
	if (!p_command)
	{
		return;
	}

	const bool merged = !m_undoStack.empty() &&
		m_undoStack.back()->CanMergeWith(*p_command);

	if (merged)
	{
		m_undoStack.back()->MergeWith(*p_command);
	}
	else
	{
		p_command->Execute();
		m_undoStack.push_back(std::move(p_command));
	}

	m_redoStack.clear();

	while (m_undoStack.size() > m_maxDepth)
	{
		m_undoStack.erase(m_undoStack.begin());
	}

	ChangedEvent.Invoke();
}

bool WpEditor::Core::CommandStack::Undo()
{
	if (m_undoStack.empty())
	{
		return false;
	}

	auto command = std::move(m_undoStack.back());
	m_undoStack.pop_back();

	command->Undo();
	m_redoStack.push_back(std::move(command));

	ChangedEvent.Invoke();

	return true;
}

bool WpEditor::Core::CommandStack::Redo()
{
	if (m_redoStack.empty())
	{
		return false;
	}

	auto command = std::move(m_redoStack.back());
	m_redoStack.pop_back();

	command->Execute();
	m_undoStack.push_back(std::move(command));

	ChangedEvent.Invoke();

	return true;
}

bool WpEditor::Core::CommandStack::CanUndo() const
{
	return !m_undoStack.empty();
}

bool WpEditor::Core::CommandStack::CanRedo() const
{
	return !m_redoStack.empty();
}

void WpEditor::Core::CommandStack::Clear()
{
	m_undoStack.clear();
	m_redoStack.clear();
	ChangedEvent.Invoke();
}

std::string WpEditor::Core::CommandStack::GetUndoName() const
{
	return m_undoStack.empty() ? std::string{} : m_undoStack.back()->GetName();
}

std::string WpEditor::Core::CommandStack::GetRedoName() const
{
	return m_redoStack.empty() ? std::string{} : m_redoStack.back()->GetName();
}

size_t WpEditor::Core::CommandStack::GetUndoCount() const
{
	return m_undoStack.size();
}

size_t WpEditor::Core::CommandStack::GetRedoCount() const
{
	return m_redoStack.size();
}

size_t WpEditor::Core::CommandStack::GetMaxDepth() const
{
	return m_maxDepth;
}
