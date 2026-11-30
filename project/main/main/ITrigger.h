#pragma once
#include <string>
#include "Events.h"

struct GameContext;

using std::string;

class ITrigger
{
public:
	virtual ~ITrigger() = default;
	virtual bool isTriggered(Events e, const GameContext& ctx) = 0;
	virtual string getTriggerDesc() const = 0;
	virtual string getTriggerKey() const = 0;
};
