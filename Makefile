CXXFLAGS = -g3 -w -fmessage-length=0

OBJS = util.o game.o

LIBS = -lfreeglut -lglu32 -lopengl32 -lfreeimage -lgdi32 -pthread

TARGET = game

$(TARGET): $(OBJS)
	$(CXX) -o $(TARGET) $(OBJS) $(LIBS)

all: $(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)