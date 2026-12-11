#pragma once

#include <kotek.core.api/include/kotek_api.h>
#include "kotek_ui_cef_application.h"

#ifdef KOTEK_USE_CEF_LIBRARY
KOTEK_BEGIN_NAMESPACE_KOTEK
	namespace UI
	{
		class ktkGameUI_CEF : public KUN_CORE ktkIGameUIManager
		{
		public:
			ktkGameUI_CEF(void);
			~ktkGameUI_CEF(void);

			void Initialize(void) noexcept override;
			void Shutdown(void) noexcept override;

		private:
			CefMainArgs m_cef_args;
			CefRefPtr<ktkCEFApplication> m_p_application;
		};
	} // namespace UI
KOTEK_END_NAMESPACE_KOTEK
#endif
