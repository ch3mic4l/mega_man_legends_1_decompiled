# Mega Man Legends decompilation. See README.md and docs/PLAN.md.

.PHONY: help hygiene

help:
	@echo "make hygiene   check every tracked file against docs/legal.md"

hygiene:
	python3 tools/check_hygiene.py --all
