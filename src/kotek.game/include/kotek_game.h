#pragma once

KOTEK_BEGIN_NAMESPACE_KOTEK
	namespace Game
	{
		bool InitializeModule_Game(KUN_CORE ktkMainManager* main_manager);

		// Main Loop
		bool ExecuteModule_Game(KUN_CORE ktkMainManager* main_manager, float dt);

		bool serializeModule_Game(void);
		bool deserializeModule_Game(void);

		bool ShutdownModule_Game(KUN_CORE ktkMainManager* main_manager);
	} // namespace Game
KOTEK_END_NAMESPACE_KOTEK