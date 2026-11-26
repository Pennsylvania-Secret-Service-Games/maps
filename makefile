FILES = main.cpp maps.cpp

make: $(FILES) 
	g++ $(FILES) -fsanitize=address
