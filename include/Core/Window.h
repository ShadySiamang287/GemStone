#pragma once

namespace GEM {

/// @defgroup core
/// @details The core parts of the Gemstone API

/// @brief this class encapsulates the win32 window
/// @ingroup core
class Window{
	public:
		Window() = default;
		
		/// @brief gets the handle to the window that was created
		/// @return the handle
		#ifdef GEM_PLATFORM_WINDOWS
		/// @brief Used by the Graphics context to bind it to a window
		/// @return Gets the windows HWND handle
		virtual HWND GetHandle() = 0;
		#endif

		/// @brief Gets the width of the window
		/// @return The width
		uint16_t GetWidth() const {
			return mWidth;
		}

		/// @brief Gets the height of the window
		/// @return The height
		uint16_t GetHeight() const {
			return mHeight;
		}

		/// @brief checks if the window should close
		/// @return if the window needs to close
		bool ShouldClose() const {
			return mShouldClose;
		}
	protected:

		bool mShouldClose = false;
		bool mResizePending = false;
		bool mIsMinimised = false;
		uint16_t mWidth = 1280;
		uint16_t mHeight = 720;
	};
}
