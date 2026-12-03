#include "AugmentManager.h"

#include <algorithm>
#include <utility>

#include "GameContext.h"

using std::any_of;
using std::move;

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

std::optional<size_t> AugmentManager::storeAugment(Augment aug, GameContext& ctx) {
	if (!aug.isValid()) {
		return std::nullopt;
	}
	currentAug.push_back(move(aug));
	if (currentAug.back().isFillerAugment()) {
		ctx.hasFillerAugment = true;
	}
	const size_t index = currentAug.size() - 1;
	const Events type = currentAug[index].getTrigger()->getEventType();
	events.SubscribeForRound(type, [this, index, type, &ctx](const GameEventData& data) {
		handleTriggerEvent(index, type, data, ctx);
	});
	return index;
}

void AugmentManager::handleTriggerEvent(size_t index, Events type, const GameEventData& data, GameContext& ctx) {
	if (type == Events::ON_ACQUIRE && data.augmentIndex != index) return;

	ctx.event = data;
	if (currentAug[index].checkTrigger(type, ctx)) {
		GameEventData effect = data;
		effect.augmentIndex = index;
		effect.augmentSource = type;
		events.Publish(Events::APPLY_AUGMENT, move(effect));
	}
}

void AugmentManager::clearAug() {
	events.ClearRoundSubscriptions();
	currentAug.clear();
	pendingOffers.clear();
	nextOfferLine = augmentOfferInterval;
}

vector<Augment> AugmentManager::generateOffers(const AugmentOfferContext& offerCtx) {
	AugmentOfferContext effective = offerCtx;
	effective.hasFillerAugment = effective.hasFillerAugment || hasFillerAugment();
	return generator.generateOffers(effective, currentAug);
}

const vector<Augment>& AugmentManager::rollOffers(const AugmentOfferContext& offerCtx) {
	pendingOffers = generateOffers(offerCtx);
	return pendingOffers;
}

const vector<Augment>& AugmentManager::rollOffersForStage(
	StageGimmickSet activeGimmicks,
	StageGimmick guaranteedGimmick) {
	AugmentOfferContext offerCtx;
	offerCtx.activeGimmicks = activeGimmicks;
	offerCtx.hasFillerAugment = hasFillerAugment();
	offerCtx.guaranteedGimmick = guaranteedGimmick;
	return rollOffers(offerCtx);
}

std::optional<size_t> AugmentManager::storeOffer(size_t index, GameContext& ctx) {
	if (index >= pendingOffers.size()) {
		return std::nullopt;
	}
	auto added = storeAugment(move(pendingOffers[index]), ctx);
	pendingOffers.clear();
	nextOfferLine += augmentOfferInterval;
	return added;
}

bool AugmentManager::applyEffect(size_t index, GameContext& ctx) {
	return index < currentAug.size() && currentAug[index].executeEffect(ctx);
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
