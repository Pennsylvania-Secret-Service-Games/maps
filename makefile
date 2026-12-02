FILES = main.cpp maps.cpp 
LIBS = -lraylib -L /opt/homebrew/lib/
FLAGS = -fsanitize=address -std=c++17
make: $(FILES) 
	g++ $(FILES) $(FLAGS) $(LIBS)
