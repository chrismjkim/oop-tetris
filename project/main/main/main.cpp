#include <stdlib.h>
#include <time.h>
#include "GameManager.h"

int main() {

	srand(static_cast<unsigned int>(time(NULL)));
	GameManager gm;
	gm.run();

	return 0;
}