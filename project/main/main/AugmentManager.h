#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Augment.h"
#include "AugmentGenerator.h"
#include "Events.h"
#include "StageGimmick.h"

using std::function;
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

	vector<size_t> matchFiltered(Events e, GameContext& ctx, const function<bool(const Augment&)>& filter);
	int dispatchFiltered(Events e, GameContext& ctx, const function<bool(const Augment&)>& filter);

public:
	AugmentManager() = default;
	explicit AugmentManager(uint32_t seed);

	// 1. Trigger × Effect 랜덤 조합으로 실제 증강 생성 (실패 시 isValid() == false)
	Augment createRandomAug(const AugmentOfferContext& offerCtx);
	Augment createRandomAug(StageGimmickSet activeGimmicks);
	Augment createRandomGimmickAug(StageGimmick gimmick);

	// 2. 증강 획득 및 관리 (획득 시 ON_ACQUIRE 즉시 적용)
	bool addAug(Augment aug, GameContext& ctx);
	bool addRandomAug(const AugmentOfferContext& offerCtx, GameContext& ctx);
	bool addRandomAug(StageGimmickSet activeGimmicks, GameContext& ctx);
	bool addRandomGimmickAug(StageGimmick gimmick, GameContext& ctx);
	void clearAug();
	void clearGimmickAugs(StageGimmick gimmick);
	void clearStageGimmickAugs();

	// 3. 랜덤 조합 후보 추첨 및 선택(획득) 플로우
	vector<Augment> generateCandidates(int count, const AugmentOfferContext& offerCtx);
	const vector<Augment>& rollOffers(int count, const AugmentOfferContext& offerCtx);
	const vector<Augment>& rollOffersForStage(
		StageGimmickSet activeGimmicks,
		StageGimmick guaranteedGimmick = StageGimmick::NONE,
		int count = 3);
	// 게임 큐에서 획득과 효과 적용을 별개 단계로 실행한다.
	std::optional<size_t> storeAugment(Augment aug, GameContext& ctx);
	std::optional<size_t> storeOffer(size_t index, GameContext& ctx);
	bool applyAcquisition(size_t index, GameContext& ctx);
	vector<size_t> matchEvent(Events e, GameContext& ctx);
	bool applyEffect(size_t index, GameContext& ctx);
	bool selectOffer(size_t index, GameContext& ctx);
	const vector<Augment>& getPendingOffers() const { return pendingOffers; }
	void clearPendingOffers() { pendingOffers.clear(); }

	// 4. 전체 / 전역 / 스테이지 기믹 묶음별 이벤트 전파
	int checkEvent(Events e, GameContext& ctx);
	int checkGlobalEvents(Events e, GameContext& ctx);
	int checkGimmickEvent(StageGimmick gimmick, Events e, GameContext& ctx);
	int checkStageGimmickEvents(Events e, GameContext& ctx);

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
