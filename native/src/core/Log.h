#pragma once

namespace ls::log
{
	// Documents\My Games\Starfield\SFSE\Logs\<name>.log. The previous file is kept as <name>.previous.log.
	bool Open(const wchar_t* name);
	void Close();

	// Not thread-safe: call it from one thread at a time. After load only the frame job writes (on the engine's main
	// thread, under SFSE's task mutex); before that SFSEPlugin_Load and the PostDataLoad message, both on the main thread.
	void Line(const char* format, ...);
}
