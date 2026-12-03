#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Augment.h"
#include "AugmentGenerator.h"
#include "EventManager.h"
#include "StageGimmick.h"

using std::string;
using std::vector;

struct GameContext;

class AugmentManager
{
private:
	int augmentOfferInterval = 10;
	int nextOfferLine = 10;

	vector<Augment> currentAug;
	vector<Augment> pendingOffers; // 다음 뜰 증강 3개
	AugmentGenerator generator;

	EventManager& events;
	void handleTriggerEvent(size_t index, Events type, const GameEventData& data, GameContext& ctx);

public:
	explicit AugmentManager(EventManager& events) : events(events) {}

	// 1. Trigger × Effect 랜덤 조합으로 실제 증강 생성 (실패 시 isValid() == false)
	Augment createRandomAug(const AugmentOfferContext& offerCtx);
	Augment createRandomAug(StageGimmickSet activeGimmicks);
	Augment createRandomGimmickAug(StageGimmick gimmick);

	// 2. 보유 증강 관리
	void clearAug();

	// 3. 랜덤 조합 후보 추첨 및 선택(획득) 플로우
	vector<Augment> generateOffers(const AugmentOfferContext& offerCtx);
	const vector<Augment>& rollOffers(const AugmentOfferContext& offerCtx);
	const vector<Augment>& rollOffersForStage(
		StageGimmickSet activeGimmicks,
		StageGimmick guaranteedGimmick = StageGimmick::NONE);
	// 게임 큐에서 획득과 효과 적용을 별개 단계로 실행한다.
	std::optional<size_t> storeAugment(Augment aug, GameContext& ctx);
	std::optional<size_t> storeOffer(size_t index, GameContext& ctx);
	bool applyEffect(size_t index, GameContext& ctx);
	const vector<Augment>& getPendingOffers() const { return pendingOffers; }
	void clearPendingOffers() { pendingOffers.clear(); }

	bool hasFillerAugment() const;
	bool hasBlueprint(const string& blueprintId) const;
	bool hasComboKey(const string& comboKey) const;

	// 전역 / 스테이지 기믹별 보유 증강 조회
	const vector<Augment>& getOwnedAugments() const { return currentAug; }
	vector<const Augment*> getGlobalAugments() const;
	vector<const Augment*> getStageGimmickAugments() const;
	vector<const Augment*> getAugmentsByGimmick(StageGimmick gimmick) const;

	AugmentGenerator& getGenerator() { return generator; }

	// getter
	int getAugmentOfferInterval() { return augmentOfferInterval; }
	int getNextOfferLine() { return nextOfferLine; }
};
