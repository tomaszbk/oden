.PHONY: all debug release check test demo

all: debug

debug:
	./build_oden.sh debug

release:
	./build_oden.sh release

check:
	./check_all.sh

test:
	./run_tests.sh

demo:
	./oden run examples/demo
