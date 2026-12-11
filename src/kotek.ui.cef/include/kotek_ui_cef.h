#pragma once

#include "kotek_ui_game_ui_manager.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
	KOTEK_BEGIN_NAMESPACE_CORE
		class ktkMainManager;
	}
KOTEK_END_NAMESPACE_KOTEK

KOTEK_BEGIN_NAMESPACE_KOTEK
	namespace UI
	{
		bool InitializeModule_UI_CEF(KUN_CORE ktkMainManager* p_main_manager);
		bool ShutdownModule_UI_CEF(KUN_CORE ktkMainManager* p_main_manager);
		bool SerializeModule_UI_CEF(KUN_CORE ktkMainManager* p_main_manager);
		bool DeserializeModule_UI_CEF(KUN_CORE ktkMainManager* p_main_manager);
	} // namespace UI
KOTEK_END_NAMESPACE_KOTEK
