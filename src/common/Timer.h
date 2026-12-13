#pragma once

#include <chrono>

class Time
{
public:

	static uint64_t now()
	{
		using namespace std::chrono;

		return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
	}
};

class Timer
{
	using Clock = std::chrono::steady_clock;

public:

	void reset()
	{
		start = Clock::now();
	}

	float elapsed() const
	{
		return std::chrono::duration<float, std::milli>(
			Clock::now() - start
		).count();
	}

	float lap()
	{
		auto now = Clock::now();

		float ms = std::chrono::duration<float, std::milli>(
			now - start
		).count();

		start = now;

		return ms;
	}

private:

	Clock::time_point start = Clock::now();
};