/**
* @project: Wperload
* @author: Wperload Tech.
* @licence: MIT
*/

#pragma once

namespace WpUI::API
{
	/**
	* Interface for any drawable class
	*/
	class IDrawable
	{
	public:
		virtual void Draw() = 0;

	protected:
		virtual ~IDrawable() = default;
	};
}
