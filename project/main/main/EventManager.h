#pragma once

#include "Events.h"
#include <functional>
#include <queue>
#include <unordered_map>
#include <vector>

using std::function;
using std::queue;
using std::unordered_map;

class EventManager
{
	private:
	using Handler = function<void()>;
	queue<Events> eventQ;
	unordered_map<Events, std::vector<Handler>> subscribers;

public:

	void Subscribe(Events event, Handler handler);
	void Publish(Events event);

	// 가장 오래된 이벤트를 꺼내 등록 순서대로 전달한다. 큐가 비어 있으면 false를 반환한다.
	bool DispatchNext();
	bool HasPendingEvents() const;
	void ClearPendingEvents();

};

