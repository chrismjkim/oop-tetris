#include "EventManager.h"
#include <utility>

void EventManager::Subscribe(Events type, Handler handler) {
	subscribers[type].push_back(std::move(handler));
}

void EventManager::Subscribe(Events type, std::function<void()> handler) {
	Subscribe(type, [handler = std::move(handler)](const GameEventData&) { handler(); });
}

void EventManager::SubscribeForRound(Events type, Handler handler) {
	roundSubscribers[type].push_back(std::move(handler));
}

void EventManager::ClearRoundSubscriptions() {
	roundSubscribers.clear();
	roundEndedDuringDispatch = dispatching;
}

void EventManager::Publish(Events type, GameEventData data) {
	auto& queue = dispatching ? children : pending;
	queue.push_back({type, std::move(data)});
}

bool EventManager::DispatchNext() {
	if (dispatching || pending.empty()) {
		return false;
	}
	auto event = std::move(pending.front());
	pending.pop_front();
	// 이벤트 처리 도중 획득한 증강은 다음 이벤트부터 받는다.
	std::vector<Handler> roundHandlers;
	const auto roundEntry = roundSubscribers.find(event.type);
	if (roundEntry != roundSubscribers.end()) {
		roundHandlers = roundEntry->second;
	}
	roundEndedDuringDispatch = false;
	dispatching = true;
	try {
		const auto entry = subscribers.find(event.type);
		if (entry != subscribers.end()) {
			for (const auto& handler : entry->second) {
				handler(event.data);
			}
		}
		for (const auto& handler : roundHandlers) {
			if (roundEndedDuringDispatch) break;
			handler(event.data);
		}
	} catch (...) {
		dispatching = false;
		children.clear();
		throw;
	}
	dispatching = false;
	// 현재 단계에서 발행한 순서를 유지하면서 부모의 다음 단계보다 먼저 처리한다.
	pending.splice(pending.begin(), children);
	return true;
}

bool EventManager::HasPendingEvents() const {
	return !pending.empty() || !children.empty();
}

void EventManager::ClearPendingEvents() {
	pending.clear();
	children.clear();
}
