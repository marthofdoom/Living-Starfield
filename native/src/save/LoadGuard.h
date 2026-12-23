#pragma once
#include <cstdint>

// The load reader's call with its end counted on every way out (Docs/PLAN-STARTER.md 4.2, 4.5 point 3).
namespace ls::save
{
	using LoadWord = std::uintptr_t;
	using LoadReadFn = LoadWord (*)(LoadWord, LoadWord, LoadWord, LoadWord);

	// begin(), then the reader. `endFailed` runs when the reader answers false (its result is `al`) and when anything
	// unwinds through this frame: a C++ exception, or a hardware exception that a handler further out catches. The DLL is
	// built with /EHsc, which promises a destructor's run for the first only; a termination handler runs for both. So this
	// function holds no object with a destructor (MSVC does not allow the two in one function).
	template <class Begin, class EndFailed>
	LoadWord GuardedLoad(LoadReadFn read, Begin begin, EndFailed endFailed, LoadWord a, LoadWord b, LoadWord c, LoadWord d)
	{
		begin();
#ifdef _MSC_VER
		LoadWord result = 0;
		__try {
			result = read(a, b, c, d);
		} __finally {
			if ((result & 0xFF) == 0) {
				endFailed();
			}
		}
		return result;
#else  // HostTest
		LoadWord result = 0;
		try {
			result = read(a, b, c, d);
		} catch (...) {
			endFailed();
			throw;
		}
		if ((result & 0xFF) == 0) {
			endFailed();
		}
		return result;
#endif
	}

	// The after-load work, then done(): also when something unwinds through it, or the load would stay open for ever.
	template <class Done>
	LoadWord FinishedLoad(LoadWord (*work)(LoadWord, LoadWord), Done done, LoadWord a, LoadWord b)
	{
		LoadWord result = 0;
#ifdef _MSC_VER
		__try {
			result = work(a, b);
		} __finally {
			done();
		}
#else
		try {
			result = work(a, b);
		} catch (...) {
			done();
			throw;
		}
		done();
#endif
		return result;
	}
}
