#pragma once
#include "ITrigger.h"

// 증강을 획득 시 발동하는 트리거
class TrgOnAcquire : public ITrigger
{
private:
	bool triggered = false; // 이미 획득했는가(이미 trigger되었는가)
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
