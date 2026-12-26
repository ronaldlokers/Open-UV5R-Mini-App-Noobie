# make app APP=<dir>: build the app in <dir> and print its size
app:
	node tools/build.mjs $(APP)

# make test: the logic, on this computer
test:
	@mkdir -p build
	@for t in tests/test_*.c; do cc -std=c11 -Wall -Wextra -Werror -Isrc $$t -o build/test && ./build/test || exit 1; done

.PHONY: app test
