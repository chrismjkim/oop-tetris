#pragma once
#include <algorithm>
#include <string>
#include "ITrigger.h"
#include "GameContext.h"

// 한 번에 N줄 이상 제거했을 때 발동하는 트리거 (예: 보너스 지급)
class TrgOnMultiLineClear : public ITrigger
{
private:
	int minLines;

public:
	explicit TrgOnMultiLineClear(int minLines = 2)
		: minLines((std::max)(1, minLines)) {}

	Events getEventType() const override { return Events::ON_CLEAR_LINE; }

	bool isTriggered(Events e, const GameContext& ctx) override {
		return e == getEventType() && ctx.event.clearedLines >= minLines;
	}

	int getMinLines() const { return minLines; }

	string getTriggerKey() const override {
		return "multi_line_clear:" + std::to_string(minLines);
	}
};
