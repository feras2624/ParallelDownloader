CXX = g++
CXXFLAGS = -std=c++17 -O2
INCLUDES = -I./includes
LIBS = -lcurl

all: downloader downloader_standalone

# downloader with pthread
downloader: downloader_server.cpp  download_logic.cpp
	$(CXX) $(CXXFLAGS) -o downloader_server downloader_server.cpp  download_logic.cpp  globals.cpp $(INCLUDES) $(LIBS) -pthread

# standalone downloader without pthread
downloader_standalone: downloader_stdio.cpp
	$(CXX) $(CXXFLAGS) -o downloader_standalone downloader_stdio.cpp $(LIBS)

# Clean
clean:
	rm -f downloader downloader_standalone
