CXX = g++
CXXFLAGS = -Wall 
LIBS = -pthread

TARGET = robot
SRC = robot.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -f $(TARGET)

