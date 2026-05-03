CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall
TARGET   = cafe_server
SRCS     = main.cpp

# Windows: link Winsock2
ifeq ($(OS),Windows_NT)
  LIBS    = -lws2_32
  CLEAN   = del /Q $(TARGET).exe 2>nul || true
else
  LIBS    =
  CLEAN   = rm -f $(TARGET)
endif

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS) $(LIBS)

clean:
	$(CLEAN)

.PHONY: all clean
