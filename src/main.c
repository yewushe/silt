
#include "common.h"
#include "vm.h"

int main(void) {
	initVM();
	interpret("!(5 - 4 > 3 * 2 == !nil)");
	freeVM();
	return 0;
}
