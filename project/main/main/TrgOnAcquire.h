#pragma once
#include "ITrigger.h"

// 증강을 획득 시 발동하는 트리거
class TrgOnAcquire : public ITrigger
{
private:
	bool triggered = false; // 이미 획득했는가(이미 trigger되었는가)

public:
	Events getEventType() const override { return Events::ON_ACQUIRE; }

	bool isTriggered(Events e, const GameContext&) override {
		if (e != getEventType() || triggered) {
			return false;
		}
		triggered = true;
		return true;
	}

	string getTriggerKey() const override {
		return "acquire";
	}
};
