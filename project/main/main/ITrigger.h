#pragma once
#include <string>
#include "Events.h"

struct GameContext;

using std::string;

// 증강의 발동 조건(Trigger)
class ITrigger
{
public:
	virtual ~ITrigger() = default;
	// 증강이 발동될 조건인지를 구체 클래스가 판정해야 함
	virtual bool isTriggered(Events e, const GameContext& ctx) = 0;
	virtual string getTriggerDesc() const = 0;
	virtual string getTriggerKey() const = 0;
};
