#pragma once

#include <string>
#include <memory>

#include "ITrigger.h"
#include "IEffect.h"
#include "StageGimmick.h"

using std::move;
using std::string;
using std::unique_ptr;

class Augment
{
private:
	string blueprintId;
	string name;
	StageGimmick gimmick = StageGimmick::NONE;
	bool uniquePerRun = false;
	unique_ptr<ITrigger> trigger;
	unique_ptr<IEffect> effect;

public:
	Augment() = default;

	Augment(string name, unique_ptr<ITrigger> t, unique_ptr<IEffect> e, StageGimmick gimmick = StageGimmick::NONE)
		: blueprintId(""),
		  name(move(name)),
		  gimmick(gimmick),
		  uniquePerRun(false),
		  trigger(move(t)),
		  effect(move(e)) {}

	Augment(
		string blueprintId,
		string name,
		unique_ptr<ITrigger> t,
		unique_ptr<IEffect> e,
		StageGimmick gimmick = StageGimmick::NONE,
		bool uniquePerRun = false)
		: blueprintId(move(blueprintId)),
		  name(move(name)),
		  gimmick(gimmick),
		  uniquePerRun(uniquePerRun),
		  trigger(move(t)),
		  effect(move(e)) {}

	bool isValid() const { return trigger != nullptr && effect != nullptr; }

	bool onEvent(Events e, GameContext& ctx) {
		if (trigger != nullptr && effect != nullptr && trigger->isTriggered(e, ctx)) {
			return effect->execute(ctx);
		}
		return false;
	}

	bool checkTrigger(Events e, const GameContext& ctx) {
		return trigger != nullptr && effect != nullptr && trigger->isTriggered(e, ctx);
	}

	bool executeEffect(GameContext& ctx) {
		return effect != nullptr && effect->execute(ctx);
	}

	const string& getBlueprintId() const { return blueprintId; }
	const string& getName() const { return name; }
	StageGimmick getGimmick() const { return gimmick; }
	bool isStageGimmickAugment() const { return gimmick != StageGimmick::NONE; }
	bool isUniquePerRun() const { return uniquePerRun; }
	bool isFillerAugment() const { return effect != nullptr && effect->isFillerEffect(); }

	string getComboKey() const {
		const string tKey = trigger != nullptr ? trigger->getTriggerKey() : "";
		const string eKey = effect != nullptr ? effect->getEffectKey() : "";
		return tKey + "=>" + eKey;
	}

	string getDescription() const {
		const string tDesc = trigger != nullptr ? trigger->getTriggerDesc() : "";
		const string eDesc = effect != nullptr ? effect->getEffectDesc() : "";
		if (tDesc.empty()) return eDesc;
		if (eDesc.empty()) return tDesc;
		return tDesc + " -> " + eDesc;
	}

	const ITrigger* getTrigger() const { return trigger.get(); }
	const IEffect* getEffect() const { return effect.get(); }
};
