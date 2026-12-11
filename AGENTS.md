# Arcade development

Games are native C++ using the pinned RAITH game API. Work in src/games and src/launcher.cpp.
Do not modify RAITH or the pinned dependency on a routine game request.
Use the real RAITH framebuffer and Touch interface, never a separate renderer or SDL in game code.
Build: pio run -e linux. Test: pio test -e test_arcade.
Do not claim real-device or LLM execution from CI alone.
