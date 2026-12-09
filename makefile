all:
	@mkdir -p build
	@g++ -std=c++26 -o build/bfppp src/bfppp.cpp

clean:
	@rm -rf build
