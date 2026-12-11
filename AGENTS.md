# Arcade development

Games are native C++ using the pinned RAITH game API. Work in src/games and src/launcher.cpp.
Do not modify RAITH or the pinned dependency on a routine game request.
Use the real RAITH framebuffer and Touch interface, never a separate renderer or SDL in game code.
Build: pio run -e linux. Preserve existing infrastructure smoke tests (pio test -e test_arcade).
Games are toy-code inside a robust runtime: no new unit or automated game acceptance tests required. Manual screenshot acceptance by the owner is sufficient.
Do not claim real-device or LLM execution from CI alone.

Required acceptance targets: NULL, Ubuntu, iPad and LLM. Windows is optional bonus acceptance; retain its existing build support.
