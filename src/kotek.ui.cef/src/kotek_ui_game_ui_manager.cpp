#include "../include/kotek_ui_game_ui_manager.h"

#ifdef KOTEK_USE_CEF_LIBRARY
KOTEK_BEGIN_NAMESPACE_KOTEK
	namespace UI
	{
		ktkGameUI_CEF::ktkGameUI_CEF(void) {}

		ktkGameUI_CEF::~ktkGameUI_CEF(void) {}

		void ktkGameUI_CEF::Initialize(void) noexcept {}

		void ktkGameUI_CEF::Shutdown(void) noexcept {}
	} // namespace UI
KOTEK_END_NAMESPACE_KOTEK
#endif
