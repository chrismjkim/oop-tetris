#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>

#include "Augment.h"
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

static constexpr std::array<AugmentCardInfo, 7> cardInfo{{
	{ "eff_fill_void", L"용접 작업", L"", L"공극 기본 1칸 채움" },
	{ "eff_increase_filler", L"충전재 증량", L"충전재 발동마다", L"발동당 충전량 +1칸" },
	{ "eff_slow_fall", L"낙하 감속", L"", L"다음 2개 낙하 20% 감소" },
	{ "eff_downgrade_adj_reinforced", L"인접 강화 약화", L"", L"인접 강화 2칸까지 해제" },
	{ "eff_compress_giant", L"비상 압축", L"거대 생성 실패 시 1회", L"일반 조각으로 재시도" },
	{ "eff_rate_thief", L"도둑 확률 감소", L"도둑 출현 확률", L"기존 확률의 60% 적용" },
	{ "eff_rate_reinforce", L"강화 확률 감소", L"블록 강화 확률", L"기존 확률의 70% 적용" },
}};

static constexpr AugmentCardInfo importedFillInfo{
	"eff_fill_void", L"반입 공극 충전", L"상대 줄 반입 시", L"반입 줄 공극 1칸 채움"
};

static constexpr std::array<AugmentCardInfo, 9> additionalCardInfo{{
	{ "eff_bonus_fill", L"보너스 지급", L"한 번에 2줄 이상 제거", L"충전재 1회 발동" },
	{ "eff_coolant", L"냉각제", L"자동 낙하 속도", L"50% 감소" },
	{ "eff_cctv", L"CCTV 설치", L"도둑 출현 확률", L"50% 감소 (곱연산)" },
	{ "eff_panic_slow", L"패닉하지 않기", L"보드 70% 이상 시", L"자동 낙하 50% 감소" },
	{ "eff_flexible_process", L"유연한 공정", L"", L"일반 충전재 1회 발동" },
	{ "eff_slow_steady", L"천천히 꾸준히", L"", L"다음 1개 낙하 50% 감소" },
	{ "eff_softener", L"연화제", L"", L"인접 강화 칸 일반화" },
	{ "eff_encore", L"앵콜", L"", L"10%로 같은 블록 등장" },
	{ "eff_artful_exit", L"갈 때도 예술로", L"", L"무작위 강화 3칸 약화" },
}};

static char getBlockLetter(BlockType type) {
	switch (type) {
	case BlockType::I: return 'I';
	case BlockType::O: return 'O';
	case BlockType::T: return 'T';
	case BlockType::J: return 'J';
	case BlockType::L: return 'L';
	case BlockType::S: return 'S';
	case BlockType::Z: return 'Z';
	}
	return '?';
}

static std::wstring_view getCardTriggerLine(const ITrigger& trigger) {
	if (const auto* block = dynamic_cast<const TrgOnBlockAction*>(&trigger)) {
		switch (block->getCondition()) {
		case BlockTriggerCondition::PLACE: return L"대상 블록 고정 시";
		case BlockTriggerCondition::COMPLETE_DESTROY: return L"대상 블록 완전 파괴 시";
		case BlockTriggerCondition::HOLD: return L"대상 블록 홀드 시";
		}
	}
	if (const auto* gimmick = dynamic_cast<const TrgOnStageGimmick*>(&trigger)) {
		switch (gimmick->getType()) {
		case GimmickTriggerType::THIEF_CANCELLED: return L"도둑 절도 취소 시";
		case GimmickTriggerType::REINFORCED_DOWNGRADED: return L"강화 칸 약화 시";
		case GimmickTriggerType::GIANT_PLACED: return L"거대 블록 고정 시";
		case GimmickTriggerType::GIANT_SPAWN_FAILED: return L"거대 생성 실패 시";
		case GimmickTriggerType::LINES_IMPORTED: return L"상대 줄 반입 시";
		}
	}
	if (dynamic_cast<const TrgOnMultiLineClear*>(&trigger) != nullptr) {
		return L"한 번에 2줄 이상 제거";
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
	if (const auto* fill = dynamic_cast<const EffectFillVoid*>(effect);
		fill != nullptr && fill->getScope() == VoidFillScope::IMPORTED_ROWS) {
		info = &importedFillInfo;
	}

	std::wstring title(info->name);
	if (const auto* block = dynamic_cast<const TrgOnBlockAction*>(trigger)) {
		title += L" (";
		title += static_cast<wchar_t>(getBlockLetter(block->getTargetShape()));
		title += L"블록)";
	}

	const auto firstLine = info->firstLine.empty() ? getCardTriggerLine(*trigger) : info->firstLine;
	return std::array{title, std::wstring(firstLine), std::wstring(info->secondLine)};
}
