TARGETS  = manager timer process launcher
# Change the input file path in launcher.cpp
all: $(TARGETS)

manager: manager.cpp useful.h
	g++ -Wall -o manager manager.cpp

timer: timer.cpp useful.h
	g++ -Wall -o timer timer.cpp

process: process.cpp useful.h
	g++ -Wall -o process process.cpp

launcher: launcher.cpp useful.h
	g++ -Wall -o launcher launcher.cpp

run: all
	@echo "Starting simulation..."
	./manager &
	sleep 0.5
	./timer &
	sleep 0.5
	./launcher > output.txt
	@echo "Simulation complete. Output written to output.txt"

clean:
	rm -f $(TARGETS)
