#include "AugmentManager.h"

#include <algorithm>
#include <utility>

#include "GameContext.h"

using std::any_of;
using std::move;
using std::remove_if;

struct ScopedChainedDispatcher
{
	GameContext& ctx;
	bool installed = false;

	ScopedChainedDispatcher(AugmentManager& manager, GameContext& ctx)
		: ctx(ctx) {
		if (!ctx.onDispatchChainedEvent) {
			ctx.onDispatchChainedEvent = [&manager, &ctx](Events chainedEvent) {
				manager.checkEvent(chainedEvent, ctx);
			};
			installed = true;
		}
	}

	~ScopedChainedDispatcher() {
		if (installed) {
			ctx.onDispatchChainedEvent = nullptr;
		}
	}
};

AugmentManager::AugmentManager(uint32_t seed)
	: generator(seed) {}

Augment AugmentManager::createRandomAug(const AugmentOfferContext& offerCtx) {
	AugmentOfferContext effective = offerCtx;
	effective.hasFillerAugment = effective.hasFillerAugment || hasFillerAugment();
	return generator.generateRandom(effective, currentAug);
}

Augment AugmentManager::createRandomAug(StageGimmickSet activeGimmicks) {
	AugmentOfferContext offerCtx;
	offerCtx.activeGimmicks = activeGimmicks;
	offerCtx.hasFillerAugment = hasFillerAugment();
	return generator.generateRandom(offerCtx, currentAug);
}

Augment AugmentManager::createRandomGimmickAug(StageGimmick gimmick) {
	AugmentOfferContext offerCtx;
	offerCtx.activeGimmicks.enable(gimmick);
	offerCtx.hasFillerAugment = hasFillerAugment();
	return generator.generateRandomForGimmick(gimmick, offerCtx, currentAug);
}

bool AugmentManager::addAug(Augment aug, GameContext& ctx) {
	if (!aug.isValid()) {
		return false;
	}
	currentAug.push_back(move(aug));
	Augment& added = currentAug.back();
	if (added.isFillerAugment()) {
		ctx.hasFillerAugment = true;
	}

	ScopedChainedDispatcher guard(*this, ctx);
	return added.onEvent(Events::ON_ACQUIRE, ctx);
}

bool AugmentManager::addRandomAug(const AugmentOfferContext& offerCtx, GameContext& ctx) {
	Augment created = createRandomAug(offerCtx);
	if (!created.isValid()) {
		return false;
	}
	addAug(move(created), ctx);
	return true;
}

bool AugmentManager::addRandomAug(StageGimmickSet activeGimmicks, GameContext& ctx) {
	Augment created = createRandomAug(activeGimmicks);
	if (!created.isValid()) {
		return false;
	}
	addAug(move(created), ctx);
	return true;
}

bool AugmentManager::addRandomGimmickAug(StageGimmick gimmick, GameContext& ctx) {
	Augment created = createRandomGimmickAug(gimmick);
	if (!created.isValid()) {
		return false;
	}
	addAug(move(created), ctx);
	return true;
}

void AugmentManager::clearAug() {
	currentAug.clear();
	pendingOffers.clear();
	nextOfferLine = augmentOfferInterval;
}

void AugmentManager::clearGimmickAugs(StageGimmick gimmick) {
	currentAug.erase(
		remove_if(currentAug.begin(), currentAug.end(), [&](const Augment& aug) {
			return aug.getGimmick() == gimmick;
		}),
		currentAug.end());
}

void AugmentManager::clearStageGimmickAugs() {
	currentAug.erase(
		remove_if(currentAug.begin(), currentAug.end(), [](const Augment& aug) {
			return aug.isStageGimmickAugment();
		}),
		currentAug.end());
}

vector<Augment> AugmentManager::generateCandidates(int count, const AugmentOfferContext& offerCtx) {
	AugmentOfferContext effective = offerCtx;
	effective.hasFillerAugment = effective.hasFillerAugment || hasFillerAugment();
	return generator.generateCandidates(count, effective, currentAug);
}

const vector<Augment>& AugmentManager::rollOffers(int count, const AugmentOfferContext& offerCtx) {
	pendingOffers = generateCandidates(count, offerCtx);
	return pendingOffers;
}

const vector<Augment>& AugmentManager::rollOffersForStage(
	StageGimmickSet activeGimmicks,
	StageGimmick guaranteedGimmick,
	int count) {
	AugmentOfferContext offerCtx;
	offerCtx.activeGimmicks = activeGimmicks;
	offerCtx.hasFillerAugment = hasFillerAugment();
	offerCtx.guaranteedGimmick = guaranteedGimmick;
	return rollOffers(count, offerCtx);
}

bool AugmentManager::selectOffer(size_t index, GameContext& ctx) {
	if (index >= pendingOffers.size()) {
		return false;
	}
	Augment chosen = move(pendingOffers[index]);
	pendingOffers.clear();
	nextOfferLine += augmentOfferInterval;
	addAug(move(chosen), ctx);
	return true;
}

int AugmentManager::dispatchFiltered(
	Events e,
	GameContext& ctx,
	const function<bool(const Augment&)>& filter) {
	ScopedChainedDispatcher guard(*this, ctx);

	vector<size_t> triggeredIndices;
	triggeredIndices.reserve(currentAug.size());
	for (size_t i = 0; i < currentAug.size(); ++i) {
		if (filter(currentAug[i]) && currentAug[i].checkTrigger(e, ctx)) {
			triggeredIndices.push_back(i);
		}
	}

	int executedCount = 0;
	for (size_t idx : triggeredIndices) {
		if (idx < currentAug.size() && currentAug[idx].executeEffect(ctx)) {
			++executedCount;
		}
	}
	return executedCount;
}

int AugmentManager::checkEvent(Events e, GameContext& ctx) {
	return dispatchFiltered(e, ctx, [](const Augment&) { return true; });
}

int AugmentManager::checkGlobalEvents(Events e, GameContext& ctx) {
	return dispatchFiltered(e, ctx, [](const Augment& aug) {
		return !aug.isStageGimmickAugment();
	});
}

int AugmentManager::checkGimmickEvent(StageGimmick gimmick, Events e, GameContext& ctx) {
	return dispatchFiltered(e, ctx, [gimmick](const Augment& aug) {
		return aug.getGimmick() == gimmick;
	});
}

int AugmentManager::checkStageGimmickEvents(Events e, GameContext& ctx) {
	return dispatchFiltered(e, ctx, [](const Augment& aug) {
		return aug.isStageGimmickAugment();
	});
}

bool AugmentManager::hasFillerAugment() const {
	return any_of(currentAug.begin(), currentAug.end(), [](const Augment& aug) {
		return aug.isFillerAugment();
	});
}

bool AugmentManager::hasBlueprint(const string& blueprintId) const {
	if (blueprintId.empty()) {
		return false;
	}
	return any_of(currentAug.begin(), currentAug.end(), [&](const Augment& aug) {
		return aug.getBlueprintId() == blueprintId;
	});
}

bool AugmentManager::hasComboKey(const string& comboKey) const {
	return any_of(currentAug.begin(), currentAug.end(), [&](const Augment& aug) {
		return aug.getComboKey() == comboKey;
	});
}

vector<const Augment*> AugmentManager::getGlobalAugments() const {
	return getAugmentsByGimmick(StageGimmick::NONE);
}

vector<const Augment*> AugmentManager::getStageGimmickAugments() const {
	vector<const Augment*> result;
	for (const auto& aug : currentAug) {
		if (aug.isStageGimmickAugment()) {
			result.push_back(&aug);
		}
	}
	return result;
}

vector<const Augment*> AugmentManager::getAugmentsByGimmick(StageGimmick gimmick) const {
	vector<const Augment*> result;
	for (const auto& aug : currentAug) {
		if (aug.getGimmick() == gimmick) {
			result.push_back(&aug);
		}
	}
	return result;
}
