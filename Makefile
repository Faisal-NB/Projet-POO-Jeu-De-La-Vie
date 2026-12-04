all: main

CXX = clang++
override CXXFLAGS += -std=c++17 -pthread -g -Wmost -Werror
# Les bibliothèques sont placées APRÈS les sources : indispensable pour l'éditeur de liens sous Linux
LDLIBS = -lsfml-graphics -lsfml-window -lsfml-system

SRCS = $(shell find . -name '.ccls-cache' -type d -prune -o -type f -name '*.cpp' -print | sed -e 's/ /\\ /g')
HEADERS = $(shell find . -name '.ccls-cache' -type d -prune -o -type f -name '*.h' -print)

main: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o "$@" $(LDLIBS)

main-debug: $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) -U_FORTIFY_SOURCE -O0 $(SRCS) -o "$@" $(LDLIBS)

# Compile puis lance les tests unitaires
test: main
	./main --test

clean:
	rm -f main main-debug
