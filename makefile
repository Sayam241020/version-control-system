# Makefile for main.cpp

# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -std=c++17

# Linker flags for OpenSSL
LDFLAGS = -lssl -lcrypto -lz -I/opt/homebrew/opt/openssl/include -L/opt/homebrew/opt/openssl/lib

# Target executable name
TARGET = mygit

# Default rule to build the program
all: $(TARGET)

# Rule to build the executable
$(TARGET): main.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp $(LDFLAGS)

# Run the program with the "init" argument
run: $(TARGET)

# Clean rule to remove the executable and any temporary files
clean:
	rm -f $(TARGET)