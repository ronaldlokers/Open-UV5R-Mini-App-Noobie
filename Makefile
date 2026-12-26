# make app APP=<dir>: build the app in <dir> and print its size
app:
	node tools/build.mjs $(APP)

# make test: the logic and the app, on this computer
test: .cache/fw
	@mkdir -p build
	@for t in tests/test_*.c; do cc -std=c11 -Wall -Wextra -Werror -Isrc -I.cache/fw/src $$t -o build/test && ./build/test || exit 1; done

.PHONY: app test

# the app test compiles against the firmware's headers; a first build fetches them
.cache/fw:
	node tools/build.mjs src
