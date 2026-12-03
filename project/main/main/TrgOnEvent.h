#pragma once
#include "ITrigger.h"

// 특정 이벤트에서 발동하는 트리거
class TrgOnEvent : public ITrigger
{
private:
	Events targetEvent;

public:
	explicit TrgOnEvent(Events te) : targetEvent(te) {}

	Events getEventType() const override { return targetEvent; }

	bool isTriggered(Events e, const GameContext&) override {
		return e == targetEvent;
	}
	string getTriggerKey() const override {
		return "event:" + std::to_string(static_cast<int>(targetEvent));
	}
};
