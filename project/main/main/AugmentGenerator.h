#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "Augment.h"
#include "BlockType.h"
#include "StageGimmick.h"
#include "TrgOnBlockAction.h"

using std::function;
using std::mt19937;
using std::string;
using std::unique_ptr;
using std::vector;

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
	GIANT_SPAWN_FAIL, // 거대 블록 생성 실패 전용
};

// 랜덤 추첨 대상 Trigger 팩토리
struct TriggerFactory
{
	string id;
	StageGimmick gimmick = StageGimmick::NONE;
	TriggerCategory category = TriggerCategory::ACTIVE_GENERAL;
	int weight = 10;
	function<unique_ptr<ITrigger>(mt19937&)> create;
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
	int weight = 10;
	function<bool(const TriggerFactory&, const ITrigger&)> isCompatible;
	function<unique_ptr<IEffect>(mt19937&, const ITrigger&)> create;
	function<string(const IEffect&)> formatShortName;
};

// Trigger 풀과 Effect 풀에서 호환되는 쌍을 무작위 추첨해 증강을 절차적으로 조합하는 생성기
class AugmentGenerator
{
private:
	mt19937 rng;
	vector<TriggerFactory> triggerPool;
	vector<EffectFactory> effectPool;

	static bool hasOwnedId(const vector<Augment>& list, const string& id);
	static bool hasOwnedComboKey(const vector<Augment>& list, const string& comboKey);
	static bool hasOwnedFiller(const vector<Augment>& list);
	static string blockTypeName(BlockType type);

	Augment generateOneInternal(
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments,
		const vector<Augment>& batchAugments,
		StageGimmick requireGimmick);

public:
	AugmentGenerator();
	explicit AugmentGenerator(uint32_t seed);

	void setSeed(uint32_t seed);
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
	static BlockType pickRandomShape(mt19937& rng);
	static BlockTriggerCondition pickRandomBlockCondition(mt19937& rng);

	// Trigger 풀 × Effect 풀에서 랜덤 조합 증강 1개 생성 (실패 시 isValid() == false)
	Augment generateRandom(
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	// 특정 스테이지 기믹에 관련된 랜덤 조합 증강 1개 생성 (실패 시 isValid() == false)
	Augment generateRandomForGimmick(
		StageGimmick gimmick,
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	// 중복 없는 랜덤 조합 후보 N개 생성
	vector<Augment> generateCandidates(
		int count,
		const AugmentOfferContext& offerCtx,
		const vector<Augment>& ownedAugments);

	const vector<TriggerFactory>& getTriggerPool() const { return triggerPool; }
	const vector<EffectFactory>& getEffectPool() const { return effectPool; }
};
