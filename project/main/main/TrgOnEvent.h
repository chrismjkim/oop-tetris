#pragma once
#include "ITrigger.h"

// 특정 이벤트에서 발동하는 트리거
class TrgOnEvent : public ITrigger
{
private:
	Events targetEvent;
	string desc;
public:
	TrgOnEvent(Events te, string desc) : targetEvent(te), desc(move(desc)) {}
	bool isTriggered(Events e, const GameContext&) override {
		return e == targetEvent;
	}
	string getTriggerDesc() const override {
		return desc;
	}

	string getTriggerKey() const override {
		return "event:" + std::to_string(static_cast<int>(targetEvent));
	}
};
