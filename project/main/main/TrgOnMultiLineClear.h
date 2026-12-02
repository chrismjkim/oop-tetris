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

	bool isTriggered(Events e, const GameContext& ctx) override {
		return e == Events::ON_CLEAR_LINE && ctx.event.clearedLines >= minLines;
	}

	int getMinLines() const { return minLines; }

	string getTriggerDesc() const override {
		return "한 번에 " + std::to_string(minLines) + "줄 이상 제거 시";
	}

	string getTriggerKey() const override {
		return "multi_line_clear:" + std::to_string(minLines);
	}
};
