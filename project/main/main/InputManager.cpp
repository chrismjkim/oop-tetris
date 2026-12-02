#include "InputManager.h"
#include "EventManager.h"
#include "KeyCode.h"

InputManager::InputManager() {}

Inputs InputManager::checkInput() {
	if (!_kbhit()) {
		return Inputs::NONE;
	}

	const int key = _getch();
	if (key == 'm' || key == 'M') {
		return Inputs::TOGGLE_MUSIC;
	}
	if (key == 0 || key == 224) {
		switch (static_cast<KeyCode>(_getch())) {
		case KeyCode::ARROW_LEFT: return Inputs::LEFT;
		case KeyCode::ARROW_RIGHT: return Inputs::RIGHT;
		case KeyCode::ARROW_DOWN: return Inputs::DOWN;
		case KeyCode::ARROW_UP: return Inputs::ROTATE;
		default: return Inputs::NONE;
		}
	}

	switch (static_cast<KeyCode>(key)) {
	case KeyCode::SPACE: return Inputs::DROP;
	case KeyCode::C: return Inputs::HOLD;
	case KeyCode::R: return Inputs::RESTART;
	case KeyCode::S: return Inputs::SKIP;
	case KeyCode::ESC: return Inputs::QUIT;
	default: return Inputs::NONE;
	}
}

void InputManager::processInput(Inputs input, EventManager& em) {
	GameEventData data;
	data.input = input;
	em.Publish(Events::FRAME_INPUT, data);
}
