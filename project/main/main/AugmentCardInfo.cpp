#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>

#include "Augment.h"
#include "BlockType.h"
#include "EffectFillVoid.h"
#include "TrgOnBlockAction.h"
#include "TrgOnBoardFull.h"
#include "TrgOnMultiLineClear.h"
#include "TrgOnStageGimmick.h"

struct AugmentCardInfo {	
	std::string_view effectId;
	std::wstring_view name;
	std::wstring_view firstLine;
	std::wstring_view secondLine;
};

static constexpr std::array<AugmentCardInfo, 6> cardInfo{{
	{ "eff_fill_void", L"용접 작업", L"", L"공극 기본 1칸 채움" },
	{ "eff_increase_filler", L"용접재 증량", L"용접 발동마다", L"발동당 용접량 +1칸" },
	{ "eff_slow_fall", L"낙하 감속", L"", L"다음 2블록 낙하 -20%" },
	{ "eff_downgrade_adj_reinforced", L"뽀득뽀득	", L"", L"인접 불순물 2칸까지 제거" },
	{ "eff_rate_thief", L"도둑 확률 감소", L"도둑 출현 확률", L"기존 확률의 60% 적용" },
	{ "eff_rate_reinforce", L"고순도", L"자재 불순물 포함 확률", L"기존 확률의 70% 적용" },
}};

static constexpr std::array<AugmentCardInfo, 12> additionalCardInfo{{
	{ "eff_slam", L"내리꽂기", L"거대 블록이 배치 이후", L"1칸을 부수고 내려감" },
	{ "eff_insurance", L"손해보험", L"도둑 절도 성공 시", L"용접 1회 발동" },
	{ "eff_strong_thief", L"힘 센 도둑", L"도둑의 절도 대상에", L"거대 자재도 포함" },
	{ "eff_bonus_fill", L"보너스 지급", L"한 번에 2줄 이상 생산", L"용접 1회 발동" },
	{ "eff_coolant", L"냉각제", L"자재 낙하 속도", L"지속 50% 감소" },
	{ "eff_cctv", L"CCTV 설치", L"도둑 출현 확률", L"50% 감소 (곱연산)" },
	{ "eff_panic_slow", L"패닉하지 않기", L"공장 70% 이상 찰 시", L"다음 자재 낙하속도 절반" },
	{ "eff_flexible_process", L"유연한 공정", L"", L"용접 1회 발동" },
	{ "eff_slow_steady", L"천천히 꾸준히", L"", L"다음 자재 낙하 -50%" },
	{ "eff_softener", L"연화제", L"철근 생산 직전", L"인접한 불순물 제거" },
	{ "eff_encore", L"앵콜", L"", L"10% 확률로 같은 자재" },
	{ "eff_artful_exit", L"갈 때도 예술로", L"", L"불순물 3칸 무작위 제거" },
}};

static std::wstring_view getCardTriggerLine(const ITrigger& trigger) {
	if (const auto* block = dynamic_cast<const TrgOnBlockAction*>(&trigger)) {
		switch (block->getCondition()) {
		case BlockTriggerCondition::PLACE: return L"대상 자재 배치 시";
		case BlockTriggerCondition::COMPLETE_DESTROY: return L"대상 자재 완전 소모 시";
		case BlockTriggerCondition::HOLD: return L"대상 자재 홀드 시";
		}
	}
	if (const auto* gimmick = dynamic_cast<const TrgOnStageGimmick*>(&trigger)) {
		switch (gimmick->getType()) {
		case GimmickTriggerType::THIEF_CANCELLED: return L"도둑 절도 방어 시";
		case GimmickTriggerType::REINFORCED_DOWNGRADED: return L"불순물 제거 시";
		case GimmickTriggerType::GIANT_PLACED: return L"거대 자재 배치 시";
		}
	}
	if (dynamic_cast<const TrgOnMultiLineClear*>(&trigger) != nullptr) {
		return L"한 번에 2줄 이상 생산";
	}
	if (dynamic_cast<const TrgOnBoardFull*>(&trigger) != nullptr) {
		return L"보드 70% 이상 점유 시";
	}
	return L"발동 시";
}

std::optional<std::array<std::wstring, 3>> makeAugmentCardText(const Augment& offer) {
	const ITrigger* trigger = offer.getTrigger();
	const IEffect* effect = offer.getEffect();
	if (trigger == nullptr || effect == nullptr) {
		return std::nullopt;
	}

	std::string_view effectId = offer.getBlueprintId();
	const auto separator = effectId.find('+');
	if (separator != std::string_view::npos) {
		effectId.remove_prefix(separator + 1);
	}

	const AugmentCardInfo* info = nullptr;
	const auto entry = std::find_if(cardInfo.begin(), cardInfo.end(), [effectId](const AugmentCardInfo& item) {
		return item.effectId == effectId;
	});
	if (entry != cardInfo.end()) {
		info = &*entry;
	}
	else {
		const auto extra = std::find_if(additionalCardInfo.begin(), additionalCardInfo.end(), [effectId](const AugmentCardInfo& item) {
			return item.effectId == effectId;
		});
		if (extra == additionalCardInfo.end()) {
			return std::nullopt;
		}
		info = &*extra;
	}


	std::wstring title(info->name);
	if (const auto* block = dynamic_cast<const TrgOnBlockAction*>(trigger)) {
		title += L" (";
		title += static_cast<wchar_t>(getBlockLetter(block->getTargetShape()));
		title += L"자재)";
	}

	const auto firstLine = info->firstLine.empty() ? getCardTriggerLine(*trigger) : info->firstLine;
	return std::array{title, std::wstring(firstLine), std::wstring(info->secondLine)};
}
