#pragma once
#include "Events.h"
#include <string>

struct GameContext;

using std::string;

class IEffect
{
public:
	virtual ~IEffect() = default;
	virtual bool execute(GameContext& ctx) = 0;
	virtual string getEffectDesc() const = 0;
	virtual string getEffectKey() const = 0;
	virtual bool isFillerEffect() const { return false; }
};
