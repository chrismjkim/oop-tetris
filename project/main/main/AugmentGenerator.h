#pragma once

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "Augment.h"
#include "BlockType.h"
#include "StageGimmick.h"
#include "TrgOnBlockAction.h"

using std::function;
using std::string;
using std::unique_ptr;
using std::vector;

// 증강을 어떤 조건에서 뽑을지를 저장하는 구조체
struct AugmentOfferContext
{
	StageGimmickSet activeGimmicks;
	bool hasFillerAugment = false;
	StageGimmick guaranteedGimmick = StageGimmick::NONE;
};

enum class TriggerCategory
{
	PASSIVE_ACQUIRE,  // 획득 시 즉시·지속 적용
	ACTIVE_PLACE,     // 블록 고정 시 (인접 칸 조작 효과 호환)
	ACTIVE_GENERAL,   // 일반 발동형 (파괴·홀드·절도 취소·강화 약화·줄 반입 등)
	THIEF_STOLEN,       // 절도 성공 전용
	GIANT_SPAWN_FAIL, // 거대 블록 생성 실패 전용
};

// 랜덤 추첨 대상 Trigger 팩토리
struct TriggerFactory
{
	string id;
	StageGimmick gimmick = StageGimmick::NONE;
	TriggerCategory category = TriggerCategory::ACTIVE_GENERAL;
	function<unique_ptr<ITrigger>()> create;
	function<string(const ITrigger&)> formatShortName;
};

// 랜덤 추첨 대상 Effect 팩토리
struct EffectFactory
{
	string id;
	StageGimmick requiredGimmick = StageGimmick::NONE;
	bool uniquePerRun = false;
	bool allowStacking = false;
	bool requireFillerAugment = false;
	function<bool(const TriggerFactory&, const ITrigger&)> isCompatible;
	function<unique_ptr<IEffect>(const ITrigger&)> create;
	function<string(const IEffect&)> formatShortName;
};

// Trigger 풀과 Effect 풀에서 호환되는 쌍을 무작위 추첨해 증강을 절차적으로 조합하는 생성기
class AugmentGenerator
{
private:
	static constexpr std::array ALL_BLOCK_CONDITIONS = {
		BlockTriggerCondition::PLACE,
		BlockTriggerCondition::COMPLETE_DESTROY,
		BlockTriggerCondition::HOLD
	};

	vector<TriggerFactory> triggerPool;
	vector<EffectFactory> effectPool;

	static bool hasOwnedId(const vector<Augment>& list, const string& id);
	static bool hasOwnedFiller(const vector<Augment>& list);
	static string blockTypeName(BlockType type) {
		return string(1, getBlockLetter(type));
	}

	Augment generateAugment(
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments,
		const vector<Augment>& batchAugments,
		StageGimmick requireGimmick);

public:
	AugmentGenerator();
	void clearPools();
	void registerTriggerFactory(TriggerFactory factory);
	void registerEffectFactory(EffectFactory factory);
	void registerDefaultTriggerPool();
	void registerDefaultEffectPool();
	void registerDefaultPools();

	// Trigger와 Effect를 직접 조합해 증강 생성
	static Augment compose(
		string id,
		string name,
		unique_ptr<ITrigger> trigger,
		unique_ptr<IEffect> effect,
		StageGimmick gimmick = StageGimmick::NONE,
		bool uniquePerRun = false);

	// 절차적 파라미터 추첨 헬퍼
	static BlockType pickRandomShape();
	static BlockTriggerCondition pickRandomBlockCondition();

	// Trigger 풀 × Effect 풀에서 랜덤 조합 증강 1개 생성 (실패 시 isValid() == false)
	Augment generateRandom(
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	// 특정 스테이지 기믹에 관련된 랜덤 조합 증강 1개 생성 (실패 시 isValid() == false)
	Augment generateRandomForGimmick(
		StageGimmick gimmick,
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	// 중복 없는 랜덤 조합 후보 최대 3개 생성
	vector<Augment> generateOffers(
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	const vector<TriggerFactory>& getTriggerPool() const { return triggerPool; }
	const vector<EffectFactory>& getEffectPool() const { return effectPool; }
};
