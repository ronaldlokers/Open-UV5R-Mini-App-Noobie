# make app APP=<dir>: build the app in <dir> and print its size
app:
	node tools/build.mjs $(APP)

.PHONY: app
