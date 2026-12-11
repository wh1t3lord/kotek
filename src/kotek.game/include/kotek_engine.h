#pragma once

KOTEK_BEGIN_NAMESPACE_KOTEK
	KOTEK_BEGIN_NAMESPACE_CORE
		class ktkMainManager;
	}
KOTEK_END_NAMESPACE_KOTEK

KOTEK_BEGIN_NAMESPACE_KOTEK
	KOTEK_BEGIN_NAMESPACE_ENGINE
		bool InitializeEngine(KUN_CORE ktkMainManager* main_manager);
		bool ExecuteEngine(KUN_CORE ktkMainManager* main_manager);
		bool ShutdownEngine(KUN_CORE ktkMainManager* main_manager);
		bool serializeEngine(void);
		bool deserializeEngine(void);
	KOTEK_END_NAMESPACE_ENGINE
KOTEK_END_NAMESPACE_KOTEK
