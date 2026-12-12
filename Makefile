# Release helpers. Building goes through the CMake presets: see README.md.

.PHONY: version
version: ## make version V=1.2.0: sets the version of Cabinet
	@echo "$(V)" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+$$' || { echo "Usage: make version V=1.2.0"; exit 1; }
	@sed -i -E 's/^(    VERSION )[0-9.]+$$/\1$(V)/' CMakeLists.txt
	@grep -q '^    VERSION $(V)$$' CMakeLists.txt || { echo "CMakeLists.txt was not changed"; exit 1; }
	@echo "Cabinet is now $(V). To release it, once committed and merged into master:"
	@echo "    git tag v$(V) && git push origin master v$(V)"
