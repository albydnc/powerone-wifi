.PHONY: test build upload mock

test:
	g++ -std=c++17 -Wall -Wextra -I powerone test/test_aurora.cpp powerone/aurora.cpp powerone/history.cpp powerone/names.cpp -o /tmp/test_aurora
	/tmp/test_aurora
	g++ -std=c++17 -Wall -Wextra -I powerone test/test_settings.cpp powerone/settings.cpp -o /tmp/test_settings
	/tmp/test_settings

build:
	pio run

upload:
	pio run -t upload

mock:
	python3 tools/mock_server.py --scenario sunny
