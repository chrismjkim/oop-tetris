#pragma once

#include "Events.h"
#include <functional>
#include <list>
#include <unordered_map>
#include <vector>

class EventManager
{
	using Handler = std::function<void(const GameEventData&)>;
	struct QueuedEvent {
		Events type;
		GameEventData data;
	};

	std::list<QueuedEvent> pending;
	std::list<QueuedEvent> children;
	std::unordered_map<Events, std::vector<Handler>> subscribers;
	std::unordered_map<Events, std::vector<Handler>> roundSubscribers;
	bool dispatching = false;
	bool roundEndedDuringDispatch = false;

public:
	void Subscribe(Events type, Handler handler);
	void Subscribe(Events type, std::function<void()> handler);
	void SubscribeForRound(Events type, Handler handler);
	void ClearRoundSubscriptions();
	void Publish(Events type, GameEventData data = {});
	bool DispatchNext();
	bool HasPendingEvents() const;
	void ClearPendingEvents();
};
