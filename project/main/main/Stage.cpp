#include "Stage.h"


Stage::Stage(int speed, int clearLine)
: speed(speed), clearLine(clearLine) {

}

int Stage::getClearLine() {
	return clearLine;
}
