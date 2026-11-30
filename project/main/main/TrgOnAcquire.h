#pragma once
#include "ITrigger.h"

class TrgOnAcquire : public ITrigger
{
private:
	bool triggered = false;
	string desc;

public:
	explicit TrgOnAcquire(string desc = "획득 시")
		: desc(move(desc)) {}

	bool isTriggered(Events e, const GameContext&) override {
		if (e != Events::ON_ACQUIRE || triggered) {
			return false;
		}
		triggered = true;
		return true;
	}

	string getTriggerDesc() const override {
		return desc;
	}

	string getTriggerKey() const override {
		return "acquire";
	}
};
