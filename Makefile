DOCKER_IMAGE ?= cirmox-dev:test
DOCKER_RUN = docker run --rm --user 0:0 --entrypoint= \
	-v "$(CURDIR):/workspace" \
	-w /workspace

BUILD_TYPE ?= Debug
JOBS ?= 4

.PHONY: test test-asan test-tsan clean-tests

test:
	$(DOCKER_RUN) $(DOCKER_IMAGE) bash -ec '\
		cmake -S . -B build/host-debug -G Ninja \
			-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
			-DCIRMOX_ENABLE_SANITIZERS=OFF \
			-DCIRMOX_ENABLE_TSAN=OFF && \
		cmake --build build/host-debug -j $(JOBS) && \
		ctest --test-dir build/host-debug --output-on-failure'

test-asan:
	$(DOCKER_RUN) $(DOCKER_IMAGE) bash -ec '\
		cmake -S . -B build/host-asan -G Ninja \
			-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
			-DCIRMOX_ENABLE_SANITIZERS=ON \
			-DCIRMOX_ENABLE_TSAN=OFF && \
		cmake --build build/host-asan -j $(JOBS) && \
		UBSAN_OPTIONS=halt_on_error=1 \
		ctest --test-dir build/host-asan --output-on-failure'

test-tsan:
	$(DOCKER_RUN) \
		--security-opt seccomp="$(CURDIR)/docker/seccomp-tsan.json" \
		$(DOCKER_IMAGE) bash -ec '\
		cmake -S . -B build/host-tsan -G Ninja \
			-DCMAKE_BUILD_TYPE=$(BUILD_TYPE) \
			-DCIRMOX_ENABLE_SANITIZERS=OFF \
			-DCIRMOX_ENABLE_TSAN=ON && \
		cmake --build build/host-tsan -j $(JOBS) && \
		TSAN_OPTIONS=halt_on_error=1 \
		ctest --test-dir build/host-tsan --output-on-failure'

clean-tests:
	rm -rf build/host-debug build/host-asan build/host-tsan