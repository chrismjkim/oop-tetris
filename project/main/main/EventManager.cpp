#include "EventManager.h"
#include <utility>

void EventManager::Subscribe(Events event, Handler handler) {
	subscribers[event].push_back(std::move(handler));
}

void EventManager::Publish(Events event) {
	eventQ.push(event);
}

bool EventManager::DispatchNext() {
	if (eventQ.empty()) {
		return false;
	}

	const Events event = eventQ.front();
	eventQ.pop();

	const auto entry = subscribers.find(event);
	if (entry != subscribers.end()) {
		for (const Handler& handler : entry->second) {
			handler();
		}
	}
	return true;
}

bool EventManager::HasPendingEvents() const {
	return !eventQ.empty();
}

void EventManager::ClearPendingEvents() {
	eventQ = {};
}
